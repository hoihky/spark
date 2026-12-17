#include <gtest/gtest.h>

#include "spark/core/SharedPtr.hpp"
#include "spark/math/AxisAlignedBox.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/assets/CachedAssetKind.hpp"
#include "spark/scene/assets/streaming/IAssetStreamer.hpp"
#include "spark/scene/assets/streaming/RegionAssetStreamer.hpp"
#include "spark/scene/assets/streaming/WorldRegionDescriptor.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/mesh/Mesh.hpp"

namespace {

Spark::WorldRegionDescriptor MakeRegion(
        const Spark::WorldRegionId id,
        const char* name,
        const Spark::Vector3& min,
        const Spark::Vector3& max,
        const char* meshKey) {
    Spark::WorldRegionDescriptor desc{};
    desc.id = id;
    desc.name = Spark::Utf8String(name);
    desc.bounds = Spark::AxisAlignedBox::FromMinMax(min, max);
    Spark::RegionAssetEntry entry{};
    entry.path = Spark::Utf8String(meshKey);
    entry.kind = Spark::CachedAssetKind::Mesh;
    entry.priority = Spark::AssetLoadPriority::High;
    desc.assets.PushBack(Spark::MoveTemp(entry));
    return desc;
}

void PumpUntilReady(Spark::RegionAssetStreamer& streamer, const Spark::WorldRegionId id, const int maxPumps = 64) {
    for (int i = 0; i < maxPumps; ++i) {
        streamer.Pump();
        if (streamer.IsRegionReady(id) || streamer.GetRegionState(id) == Spark::RegionStreamingState::Failed) {
            return;
        }
    }
}

}  // namespace

TEST(RegionAssetStreamerTest, LoadAndUnloadPinsThroughAssetHandle) {
    Spark::GameWorld world{};
    constexpr const char* kKey = "spark/stream/region_a_cube";
    auto mesh = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String(kKey));
    *mesh = Spark::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);
    ASSERT_GE(world.Assets().GetAssetRetainCount(Spark::CachedAssetKind::Mesh, kKey), 1u);
    const std::uint32_t retainBefore = world.Assets().GetAssetRetainCount(Spark::CachedAssetKind::Mesh, kKey);

    Spark::RegionAssetStreamer streamer{world};
    ASSERT_TRUE(streamer.RegisterRegion(MakeRegion(
            1u,
            "RegionA",
            Spark::Vector3{-10.0F, -1.0F, -10.0F},
            Spark::Vector3{10.0F, 5.0F, 10.0F},
            kKey)));

    ASSERT_TRUE(streamer.LoadRegion(1u));
    PumpUntilReady(streamer, 1u);
    ASSERT_TRUE(streamer.IsRegionReady(1u)) << streamer.GetRegionError(1u).CStr();
    EXPECT_GE(streamer.GetPinnedHandleCount(1u), 1u);
    EXPECT_GT(world.Assets().GetAssetRetainCount(Spark::CachedAssetKind::Mesh, kKey), retainBefore);

    ASSERT_TRUE(streamer.UnloadRegion(1u));
    EXPECT_EQ(streamer.GetRegionState(1u), Spark::RegionStreamingState::Unloaded);
    EXPECT_EQ(streamer.GetPinnedHandleCount(1u), 0u);
    EXPECT_EQ(world.Assets().GetAssetRetainCount(Spark::CachedAssetKind::Mesh, kKey), retainBefore);
}

TEST(RegionAssetStreamerTest, DependencyLoadsBeforeDependentReady) {
    Spark::GameWorld world{};
    constexpr const char* kKeyA = "spark/stream/dep_a";
    constexpr const char* kKeyB = "spark/stream/dep_b";
    auto meshA = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String(kKeyA));
    *meshA = Spark::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(meshA, kKeyA);
    auto meshB = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String(kKeyB));
    *meshB = Spark::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(meshB, kKeyB);

    Spark::RegionAssetStreamer streamer{world};
    Spark::WorldRegionDescriptor regionA = MakeRegion(
            10u,
            "A",
            Spark::Vector3{-1.0F, -1.0F, -1.0F},
            Spark::Vector3{1.0F, 1.0F, 1.0F},
            kKeyA);
    Spark::WorldRegionDescriptor regionB = MakeRegion(
            11u,
            "B",
            Spark::Vector3{2.0F, -1.0F, -1.0F},
            Spark::Vector3{4.0F, 1.0F, 1.0F},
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
    Spark::GameWorld world{};
    constexpr const char* kKey = "spark/stream/bounds_cube";
    auto mesh = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String(kKey));
    *mesh = Spark::Mesh::CreateUnitCube();
    world.Assets().RegisterMesh(mesh, kKey);

    Spark::RegionAssetStreamer streamer{world};
    ASSERT_TRUE(streamer.RegisterRegion(MakeRegion(
            20u,
            "Near",
            Spark::Vector3{0.0F, 0.0F, 0.0F},
            Spark::Vector3{10.0F, 10.0F, 10.0F},
            kKey)));
    ASSERT_TRUE(streamer.RegisterRegion(MakeRegion(
            21u,
            "Far",
            Spark::Vector3{100.0F, 0.0F, 0.0F},
            Spark::Vector3{110.0F, 10.0F, 10.0F},
            kKey)));

    Spark::Array<Spark::WorldRegionId> hits{};
    streamer.CollectRegionsContaining(Spark::Vector3{5.0F, 5.0F, 5.0F}, hits);
    ASSERT_EQ(hits.GetSize(), 1u);
    EXPECT_EQ(hits[0], 20u);
    EXPECT_TRUE(streamer.RegionContainsPoint(20u, Spark::Vector3{5.0F, 5.0F, 5.0F}));
    EXPECT_FALSE(streamer.RegionContainsPoint(21u, Spark::Vector3{5.0F, 5.0F, 5.0F}));
}

TEST(RegionAssetStreamerTest, InterfacePolymorphism) {
    Spark::GameWorld world{};
    Spark::RegionAssetStreamer concrete{world};
    Spark::IAssetStreamer& streamer = concrete;
    Spark::WorldRegionDescriptor desc{};
    desc.id = 99u;
    desc.name = Spark::Utf8String("Empty");
    desc.bounds = Spark::AxisAlignedBox::FromMinMax(Spark::Vector3::Zero, Spark::Vector3::One);
    ASSERT_TRUE(streamer.RegisterRegion(desc));
    ASSERT_TRUE(streamer.LoadRegion(99u));
    streamer.Pump();
    EXPECT_TRUE(streamer.IsRegionReady(99u));
    EXPECT_TRUE(streamer.UnloadRegion(99u));
}
