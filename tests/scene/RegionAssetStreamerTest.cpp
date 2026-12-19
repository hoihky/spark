#include <gtest/gtest.h>

#include "afire/core/SharedPtr.hpp"
#include "afire/math/AxisAlignedBox.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/assets/CachedAssetKind.hpp"
#include "afire/scene/assets/streaming/IAssetStreamer.hpp"
#include "afire/scene/assets/streaming/RegionAssetStreamer.hpp"
#include "afire/scene/assets/streaming/WorldRegionDescriptor.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/Mesh.hpp"

namespace {

Afire::WorldRegionDescriptor MakeRegion(
        const Afire::WorldRegionId id,
        const char* name,
        const Afire::Vector3& min,
        const Afire::Vector3& max,
        const char* meshKey) {
    Afire::WorldRegionDescriptor desc{};
    desc.id = id;
    desc.name = Afire::Utf8String(name);
    desc.bounds = Afire::AxisAlignedBox::FromMinMax(min, max);
    Afire::RegionAssetEntry entry{};
    entry.path = Afire::Utf8String(meshKey);
    entry.kind = Afire::CachedAssetKind::Mesh;
    entry.priority = Afire::AssetLoadPriority::High;
    desc.assets.PushBack(Afire::MoveTemp(entry));
    return desc;
}

void PumpUntilReady(Afire::RegionAssetStreamer& streamer, const Afire::WorldRegionId id, const int maxPumps = 64) {
    for (int i = 0; i < maxPumps; ++i) {
        streamer.Pump();
        if (streamer.IsRegionReady(id) || streamer.GetRegionState(id) == Afire::RegionStreamingState::Failed) {
            return;
        }
    }
}

}  // namespace

TEST(RegionAssetStreamerTest, LoadAndUnloadPinsThroughAssetHandle) {
    Afire::GameWorld world{};
    constexpr const char* kKey = "afire/stream/region_a_cube";
    auto mesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String(kKey));
    *mesh = Afire::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);
    ASSERT_GE(world.Assets().GetAssetRetainCount(Afire::CachedAssetKind::Mesh, kKey), 1u);
    const std::uint32_t retainBefore = world.Assets().GetAssetRetainCount(Afire::CachedAssetKind::Mesh, kKey);

    Afire::RegionAssetStreamer streamer{world};
    ASSERT_TRUE(streamer.RegisterRegion(MakeRegion(
            1u,
            "RegionA",
            Afire::Vector3{-10.0F, -1.0F, -10.0F},
            Afire::Vector3{10.0F, 5.0F, 10.0F},
            kKey)));

    ASSERT_TRUE(streamer.LoadRegion(1u));
    PumpUntilReady(streamer, 1u);
    ASSERT_TRUE(streamer.IsRegionReady(1u)) << streamer.GetRegionError(1u).CStr();
    EXPECT_GE(streamer.GetPinnedHandleCount(1u), 1u);
    EXPECT_GT(world.Assets().GetAssetRetainCount(Afire::CachedAssetKind::Mesh, kKey), retainBefore);

    ASSERT_TRUE(streamer.UnloadRegion(1u));
    EXPECT_EQ(streamer.GetRegionState(1u), Afire::RegionStreamingState::Unloaded);
    EXPECT_EQ(streamer.GetPinnedHandleCount(1u), 0u);
    EXPECT_EQ(world.Assets().GetAssetRetainCount(Afire::CachedAssetKind::Mesh, kKey), retainBefore);
}

TEST(RegionAssetStreamerTest, DependencyLoadsBeforeDependentReady) {
    Afire::GameWorld world{};
    constexpr const char* kKeyA = "afire/stream/dep_a";
    constexpr const char* kKeyB = "afire/stream/dep_b";
    auto meshA = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String(kKeyA));
    *meshA = Afire::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(meshA, kKeyA);
    auto meshB = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String(kKeyB));
    *meshB = Afire::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(meshB, kKeyB);

    Afire::RegionAssetStreamer streamer{world};
    Afire::WorldRegionDescriptor regionA = MakeRegion(
            10u,
            "A",
            Afire::Vector3{-1.0F, -1.0F, -1.0F},
            Afire::Vector3{1.0F, 1.0F, 1.0F},
            kKeyA);
    Afire::WorldRegionDescriptor regionB = MakeRegion(
            11u,
            "B",
            Afire::Vector3{2.0F, -1.0F, -1.0F},
            Afire::Vector3{4.0F, 1.0F, 1.0F},
            kKeyB);
    regionB.dependsOn.PushBack(10u);

    ASSERT_TRUE(streamer.RegisterRegion(regionA));
    ASSERT_TRUE(streamer.RegisterRegion(regionB));
    ASSERT_TRUE(streamer.LoadRegion(11u));
    PumpUntilReady(streamer, 11u);
    EXPECT_TRUE(streamer.IsRegionReady(10u));
    EXPECT_TRUE(streamer.IsRegionReady(11u));
}

TEST(RegionAssetStreamerTest, CollectRegionsContainingUsesBounds) {
    Afire::GameWorld world{};
    constexpr const char* kKey = "afire/stream/bounds_cube";
    auto mesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String(kKey));
    *mesh = Afire::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);

    Afire::RegionAssetStreamer streamer{world};
    ASSERT_TRUE(streamer.RegisterRegion(MakeRegion(
            20u,
            "Near",
            Afire::Vector3{0.0F, 0.0F, 0.0F},
            Afire::Vector3{10.0F, 10.0F, 10.0F},
            kKey)));
    ASSERT_TRUE(streamer.RegisterRegion(MakeRegion(
            21u,
            "Far",
            Afire::Vector3{100.0F, 0.0F, 0.0F},
            Afire::Vector3{110.0F, 10.0F, 10.0F},
            kKey)));

    Afire::Array<Afire::WorldRegionId> hits{};
    streamer.CollectRegionsContaining(Afire::Vector3{5.0F, 5.0F, 5.0F}, hits);
    ASSERT_EQ(hits.GetSize(), 1u);
    EXPECT_EQ(hits[0], 20u);
    EXPECT_TRUE(streamer.RegionContainsPoint(20u, Afire::Vector3{5.0F, 5.0F, 5.0F}));
    EXPECT_FALSE(streamer.RegionContainsPoint(21u, Afire::Vector3{5.0F, 5.0F, 5.0F}));
}

TEST(RegionAssetStreamerTest, InterfacePolymorphism) {
    Afire::GameWorld world{};
    Afire::RegionAssetStreamer concrete{world};
    Afire::IAssetStreamer& streamer = concrete;
    Afire::WorldRegionDescriptor desc{};
    desc.id = 99u;
    desc.name = Afire::Utf8String("Empty");
    desc.bounds = Afire::AxisAlignedBox::FromMinMax(Afire::Vector3::Zero, Afire::Vector3::One);
    ASSERT_TRUE(streamer.RegisterRegion(desc));
    ASSERT_TRUE(streamer.LoadRegion(99u));
    streamer.Pump();
    EXPECT_TRUE(streamer.IsRegionReady(99u));
    EXPECT_TRUE(streamer.UnloadRegion(99u));
}
