#include <gtest/gtest.h>

#include "spark/core/SharedPtr.hpp"
#include "spark/scene/assets/AssetHandle.hpp"
#include "spark/scene/assets/AssetLoadEvents.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/mesh/Mesh.hpp"

namespace {

struct LoadProbe {
    int ready = 0;
    int failed = 0;
    int cancelled = 0;

    static void OnEvent(const Spark::AssetLoadEvent& event, void* userData) {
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
    Spark::GameWorld world{};
    constexpr const char* kKey = "spark/test/lifetime_cube";
    auto mesh = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String(kKey));
    *mesh = Spark::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);
    ASSERT_TRUE(world.Assets().TryGetMeshByKeyOrPath(kKey));
    EXPECT_GE(world.Assets().GetAssetRetainCount(Spark::CachedAssetKind::Mesh, kKey), 1u);

    {
        Spark::AssetHandle handle = world.Assets().HoldAsset(Spark::CachedAssetKind::Mesh, kKey);
        ASSERT_TRUE(handle);
        EXPECT_GE(world.Assets().GetAssetRetainCount(Spark::CachedAssetKind::Mesh, kKey), 2u);
    }

    EXPECT_GE(world.Assets().GetAssetRetainCount(Spark::CachedAssetKind::Mesh, kKey), 1u);
    EXPECT_TRUE(world.Assets().ReleaseMesh(kKey));
    EXPECT_FALSE(static_cast<bool>(world.Assets().TryGetMeshByKeyOrPath(kKey)));
    EXPECT_EQ(world.Assets().GetAssetRetainCount(Spark::CachedAssetKind::Mesh, kKey), 0u);
}

TEST(AssetLifetimeApiTest, HoldAssetKeepsEntryUntilLastRelease) {
    Spark::GameWorld world{};
    constexpr const char* kKey = "spark/test/acquire_cube";
    auto mesh = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String(kKey));
    *mesh = Spark::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);

    Spark::AssetHandle held = world.Assets().HoldAsset(Spark::CachedAssetKind::Mesh, kKey);
    ASSERT_TRUE(held);
    // Register pin + handle pin. Dropping the register pin must not evict while handle lives.
    (void)world.Assets().ReleaseMesh(kKey);
    EXPECT_TRUE(static_cast<bool>(world.Assets().TryGetMeshByKeyOrPath(kKey)));

    held.Reset();
    EXPECT_FALSE(static_cast<bool>(world.Assets().TryGetMeshByKeyOrPath(kKey)));
}

TEST(AssetLifetimeApiTest, CancelLoadDiscardsQueuedOrInFlightResult) {
    Spark::GameWorld world{};
    LoadProbe probe{};
    Spark::AssetLoadRequest request{};
    request.path = "spark/test/does_not_exist_cancel.obj";
    request.kind = Spark::AssetLoadJobKind::MeshObj;
    request.priority = Spark::AssetLoadPriority::Normal;
    request.callback = Spark::AssetLoadCallback{&LoadProbe::OnEvent, &probe};

    world.Assets().RequestLoad(request);
    EXPECT_TRUE(world.Assets().CancelLoad(request.path, request.kind));

    for (int i = 0; i < 64; ++i) {
        world.Assets().Pump();
        if (world.Assets().OutstandingLoadCount() == 0u
                && world.Assets().GetLoadState(request.path, request.kind) != Spark::AssetLoadState::Loading
                && world.Assets().GetLoadState(request.path, request.kind) != Spark::AssetLoadState::Queued) {
            break;
        }
    }

    const Spark::AssetLoadState state = world.Assets().GetLoadState(request.path, request.kind);
    EXPECT_TRUE(
            state == Spark::AssetLoadState::Cancelled
            || state == Spark::AssetLoadState::Failed);
    // Queued cancel notifies immediately; in-flight cancel notifies from Pump as Cancelled.
    if (state == Spark::AssetLoadState::Cancelled) {
        EXPECT_GE(probe.cancelled, 1);
    }
    EXPECT_FALSE(static_cast<bool>(world.Assets().TryGetMeshByKeyOrPath(request.path)));
}

TEST(AssetLifetimeApiTest, HigherPriorityAcceptedAndCancelAllClearsRemainingQueue) {
    Spark::GameWorld world{};
    Spark::AssetLoadRequest low{};
    low.path = "spark/test/priority_low.obj";
    low.kind = Spark::AssetLoadJobKind::MeshObj;
    low.priority = Spark::AssetLoadPriority::Low;

    Spark::AssetLoadRequest critical{};
    critical.path = "spark/test/priority_critical.obj";
    critical.kind = Spark::AssetLoadJobKind::MeshObj;
    critical.priority = Spark::AssetLoadPriority::Critical;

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
    Spark::GameWorld world{};
    LoadProbe probe{};
    Spark::AssetLoadRequest a{};
    a.path = "spark/test/batch_a.obj";
    a.kind = Spark::AssetLoadJobKind::MeshObj;
    a.callback = Spark::AssetLoadCallback{&LoadProbe::OnEvent, &probe};
    Spark::AssetLoadRequest b = a;
    b.path = "spark/test/batch_b.obj";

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
