#include <gtest/gtest.h>

#include <sys/stat.h>

#include "afire/config.hpp"
#include "afire/ecs/components/tilemap/TilemapMapSourceComponent.hpp"
#include "afire/ecs/components/world/SpawnPointComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"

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

TEST(PlatformerLevelSceneRoundTripTest, BundledPlatformerLevelPreservesMapSourceAndSpawn) {
    Afire::Utf8String scenePath(AFIRE_ASSETS_DIR);
    scenePath.AppendUtf8("/scenes/platformer_level.afirescene");
    struct stat fileStat {};
    if (stat(scenePath.CStr(), &fileStat) != 0 || !S_ISREG(fileStat.st_mode)) {
        GTEST_SKIP() << "platformer_level.afirescene not available";
    }

    Afire::SceneDeserializer deserializer{};
    Afire::SceneDocument original{};
    ASSERT_TRUE(deserializer.ReadFromFile(scenePath.CStr(), original));

    Afire::GameWorld world{};
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = AFIRE_ASSETS_DIR;
    applyCtx.assetLoader = &world.Assets().Loader();
    ASSERT_TRUE(deserializer.Apply(original, world, applyCtx));

    const Afire::GameObject* level = FindByName(world, "Level");
    ASSERT_NE(level, nullptr);
    const Afire::TilemapMapSourceComponent* mapSource = level->GetComponent<Afire::TilemapMapSourceComponent>();
    ASSERT_NE(mapSource, nullptr);
    EXPECT_NE(std::strstr(mapSource->GetTmxPath().CStr(), "sampleMap.tmx"), nullptr);

    const Afire::GameObject* spawn = FindByName(world, "PlayerSpawn");
    ASSERT_NE(spawn, nullptr);
    const Afire::SpawnPointComponent* spawnPoint = spawn->GetComponent<Afire::SpawnPointComponent>();
    ASSERT_NE(spawnPoint, nullptr);
    EXPECT_STREQ(spawnPoint->GetSpawnName().CStr(), "Player");

    Afire::SceneSerializer serializer{};
    Afire::SceneDocument captured = serializer.Capture(world, {}, {});
    Afire::Utf8String serialized{};
    ASSERT_TRUE(serializer.WriteToString(captured, serialized));

    Afire::SceneDocument reparsed{};
    ASSERT_TRUE(deserializer.ReadFromString(serialized.CStr(), reparsed));
    EXPECT_EQ(reparsed.entities.GetSize(), original.entities.GetSize());

    const Afire::EntityRecord* levelEntity = nullptr;
    for (std::size_t i = 0; i < reparsed.entities.GetSize(); ++i) {
        if (reparsed.entities[i].name == Afire::Utf8String("Level")) {
            levelEntity = &reparsed.entities[i];
            break;
        }
    }
    ASSERT_NE(levelEntity, nullptr);
    bool foundMapSource = false;
    for (std::size_t ci = 0; ci < levelEntity->components.GetSize(); ++ci) {
        if (levelEntity->components[ci].kind == Afire::Utf8String("tilemap_map_source")) {
            foundMapSource = true;
            EXPECT_NE(std::strstr(levelEntity->components[ci].payload.CStr(), "sampleMap.tmx"), nullptr);
            break;
        }
    }
    EXPECT_TRUE(foundMapSource);
}
