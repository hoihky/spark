#include <gtest/gtest.h>

#include <sys/stat.h>

#include "afire/config.hpp"
#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapGameplayGridComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapMapSourceComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"
#include "afire/scene/tilemap/TilemapGameplayPlacement.hpp"
#include "afire/scene/tilemap/TilemapGameplayWalkRule.hpp"

namespace {

const Afire::GameObject* FindByName(const Afire::GameWorld& world, const char* name) {
    const Afire::GameObject* found = nullptr;
    world.Entities().ForEach([&](const Afire::GameObject* object) {
        if (found == nullptr && object != nullptr && object->GetName() == Afire::Utf8String(name)) {
            found = object;
        }
    });
    return found;
}

}  // namespace

TEST(TilemapGameplayPlacementTest, P0SpawnUsesLargestWalkableRegionNearCourtyard) {
    Afire::Utf8String scenePath(AFIRE_ASSETS_DIR);
    scenePath.AppendUtf8("/scenes/platformer_level.afirescene");
    struct stat fileStat {};
    if (stat(scenePath.CStr(), &fileStat) != 0 || !S_ISREG(fileStat.st_mode)) {
        GTEST_SKIP() << "platformer_level.afirescene not available";
    }

    Afire::SceneDeserializer deserializer{};
    Afire::SceneDocument document{};
    ASSERT_TRUE(deserializer.ReadFromFile(scenePath.CStr(), document));

    Afire::GameWorld world{};
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = AFIRE_ASSETS_DIR;
    applyCtx.assetLoader = &world.Assets().Loader();
    ASSERT_TRUE(deserializer.Apply(document, world, applyCtx));

    Afire::GameObject* level = const_cast<Afire::GameObject*>(FindByName(world, "Level"));
    ASSERT_NE(level, nullptr);
    Afire::TilemapComponent* tilemap = level->GetComponent<Afire::TilemapComponent>();
    ASSERT_NE(tilemap, nullptr);

    Afire::TilemapMapSourceComponent* mapSource = level->GetComponent<Afire::TilemapMapSourceComponent>();
    if (mapSource == nullptr) {
        GTEST_SKIP() << "Level has no TilemapMapSourceComponent";
    }
    mapSource->SetImportOnAttach(false);
    ASSERT_TRUE(mapSource->ImportNow(*level, world));

    Afire::ApplyDefaultGameplayLayerFlags(*tilemap);

    auto* walkGrid = level->GetComponent<Afire::TilemapGameplayGridComponent>();
    if (walkGrid == nullptr) {
        walkGrid = level->AddComponent<Afire::TilemapGameplayGridComponent>();
    }
    walkGrid->SetWalkRule(Afire::TilemapGameplayWalkRule::CollisionAligned);
    walkGrid->RequestRebake();
    walkGrid->RebakeIfNeeded(*level);

    const Afire::IGridWalkability& walk = walkGrid->GetWalkability();
    const Afire::TilemapGridFrame& frame = walkGrid->GetGridFrame();

    Afire::GridPathfinder::Cell spawn{};
    const Afire::Vector2 courtyardHint{15.5F, 9.5F};
    ASSERT_TRUE(Afire::PickSpawnInLargestWalkableRegion(walk, frame, courtyardHint, 5U, spawn));

    EXPECT_TRUE(Afire::IsWalkableMapCell(walk, frame, spawn.x, spawn.y));
    EXPECT_TRUE(Afire::IsWalkableMapCell(walk, frame, 15, 9));

    const float nearCourtyardDx = static_cast<float>(spawn.x - 15);
    const float nearCourtyardDy = static_cast<float>(spawn.y - 9);
    EXPECT_LT(nearCourtyardDx * nearCourtyardDx + nearCourtyardDy * nearCourtyardDy, 9.0F);

    const float roofPatchDx = static_cast<float>(spawn.x - 8);
    const float roofPatchDy = static_cast<float>(spawn.y - 14);
    EXPECT_GT(roofPatchDx * roofPatchDx + roofPatchDy * roofPatchDy, 16.0F);
}
