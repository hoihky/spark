#include <gtest/gtest.h>

#include "afire/core/SharedPtr.hpp"
#include "afire/scene/assets/AssetHandle.hpp"
#include "afire/scene/assets/AssetLoadEvents.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/Mesh.hpp"

namespace {

struct LoadProbe {
    int ready = 0;
    int failed = 0;
    int cancelled = 0;

    static void OnEvent(const Afire::AssetLoadEvent& event, void* userData) {
        auto* self = static_cast<LoadProbe*>(userData);
        if (event.Succeeded()) {
            ++self->ready;
        } else if (event.Failed()) {
            ++self->failed;
        } else if (event.WasCancelled()) {
            ++self->cancelled;
        }
    }
};

}  // namespace

TEST(AssetLifetimeApiTest, AssetHandleReleaseEvictsRegisteredMesh) {
    Afire::GameWorld world{};
    constexpr const char* kKey = "afire/test/lifetime_cube";
    auto mesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String(kKey));
    *mesh = Afire::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);
    ASSERT_TRUE(world.Assets().TryGetMeshByKeyOrPath(kKey));
    EXPECT_GE(world.Assets().GetAssetRetainCount(Afire::CachedAssetKind::Mesh, kKey), 1u);

    {
        Afire::AssetHandle handle = world.Assets().HoldAsset(Afire::CachedAssetKind::Mesh, kKey);
        ASSERT_TRUE(handle);
        EXPECT_GE(world.Assets().GetAssetRetainCount(Afire::CachedAssetKind::Mesh, kKey), 2u);
    }

    EXPECT_GE(world.Assets().GetAssetRetainCount(Afire::CachedAssetKind::Mesh, kKey), 1u);
    EXPECT_TRUE(world.Assets().ReleaseMesh(kKey));
    EXPECT_FALSE(static_cast<bool>(world.Assets().TryGetMeshByKeyOrPath(kKey)));
    EXPECT_EQ(world.Assets().GetAssetRetainCount(Afire::CachedAssetKind::Mesh, kKey), 0u);
}

TEST(AssetLifetimeApiTest, HoldAssetKeepsEntryUntilLastRelease) {
    Afire::GameWorld world{};
    constexpr const char* kKey = "afire/test/acquire_cube";
    auto mesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String(kKey));
    *mesh = Afire::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);

    Afire::AssetHandle held = world.Assets().HoldAsset(Afire::CachedAssetKind::Mesh, kKey);
    ASSERT_TRUE(held);
    // Register pin + handle pin. Dropping the register pin must not evict while handle lives.
    (void)world.Assets().ReleaseMesh(kKey);
    EXPECT_TRUE(static_cast<bool>(world.Assets().TryGetMeshByKeyOrPath(kKey)));

    held.Reset();
    EXPECT_FALSE(static_cast<bool>(world.Assets().TryGetMeshByKeyOrPath(kKey)));
}

TEST(AssetLifetimeApiTest, CancelLoadDiscardsQueuedOrInFlightResult) {
    Afire::GameWorld world{};
    LoadProbe probe{};
    Afire::AssetLoadRequest request{};
    request.path = "afire/test/does_not_exist_cancel.obj";
    request.kind = Afire::AssetLoadJobKind::MeshObj;
    request.priority = Afire::AssetLoadPriority::Normal;
    request.callback = Afire::AssetLoadCallback{&LoadProbe::OnEvent, &probe};

    world.Assets().RequestLoad(request);
    EXPECT_TRUE(world.Assets().CancelLoad(request.path, request.kind));

    for (int i = 0; i < 64; ++i) {
        world.Assets().Pump();
        if (world.Assets().OutstandingLoadCount() == 0u
                && world.Assets().GetLoadState(request.path, request.kind) != Afire::AssetLoadState::Loading
                && world.Assets().GetLoadState(request.path, request.kind) != Afire::AssetLoadState::Queued) {
            break;
        }
    }

    const Afire::AssetLoadState state = world.Assets().GetLoadState(request.path, request.kind);
    EXPECT_TRUE(
            state == Afire::AssetLoadState::Cancelled
            || state == Afire::AssetLoadState::Failed);
    // Queued cancel notifies immediately; in-flight cancel notifies from Pump as Cancelled.
    if (state == Afire::AssetLoadState::Cancelled) {
        EXPECT_GE(probe.cancelled, 1);
    }
    EXPECT_FALSE(static_cast<bool>(world.Assets().TryGetMeshByKeyOrPath(request.path)));
}

TEST(AssetLifetimeApiTest, HigherPriorityAcceptedAndCancelAllClearsRemainingQueue) {
    Afire::GameWorld world{};
    Afire::AssetLoadRequest low{};
    low.path = "afire/test/priority_low.obj";
    low.kind = Afire::AssetLoadJobKind::MeshObj;
    low.priority = Afire::AssetLoadPriority::Low;

    Afire::AssetLoadRequest critical{};
    critical.path = "afire/test/priority_critical.obj";
    critical.kind = Afire::AssetLoadJobKind::MeshObj;
    critical.priority = Afire::AssetLoadPriority::Critical;

    world.Assets().RequestLoad(low);
    world.Assets().RequestLoad(critical);
    world.Assets().CancelAllQueuedLoads();
    EXPECT_EQ(world.Assets().PendingLoadCount(), 0u);

    // Any job still decoding is marked cancel-requested; Pump discards without caching.
    for (int i = 0; i < 64; ++i) {
        world.Assets().Pump();
        if (world.Assets().OutstandingLoadCount() == 0u) {
            break;
        }
    }
    EXPECT_EQ(world.Assets().OutstandingLoadCount(), 0u);
}

TEST(AssetLifetimeApiTest, RequestLoadCallbackOnCancelAllQueued) {
    Afire::GameWorld world{};
    LoadProbe probe{};
    Afire::AssetLoadRequest a{};
    a.path = "afire/test/batch_a.obj";
    a.kind = Afire::AssetLoadJobKind::MeshObj;
    a.callback = Afire::AssetLoadCallback{&LoadProbe::OnEvent, &probe};
    Afire::AssetLoadRequest b = a;
    b.path = "afire/test/batch_b.obj";

    world.Assets().RequestLoad(a);
    world.Assets().RequestLoad(b);
    world.Assets().CancelAllQueuedLoads();
    for (int i = 0; i < 64; ++i) {
        world.Assets().Pump();
        if (world.Assets().OutstandingLoadCount() == 0u) {
            break;
        }
    }
    // At least the still-queued jobs report Cancelled; in-flight may fail after decode.
    EXPECT_GE(probe.cancelled + probe.failed, 1);
    EXPECT_EQ(world.Assets().PendingLoadCount(), 0u);
}
