#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/ecs/components/ai/AiAgentComponent.hpp"
#include "afire/ecs/components/ai/PerceptionSensorComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/2d/BoxCollider2DComponent.hpp"
#include "afire/ecs/components/physics/2d/DistanceJoint2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/ecs/components/physics/2d/TilemapCollider2DComponent.hpp"
#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapGameplayGridComponent.hpp"
#include "afire/ecs/components/ui/UiCanvasComponent.hpp"
#include "afire/ecs/components/world/SpawnPointComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/scene/tilemap/Tileset.hpp"
#include "afire/ui/afire/controls/AfireControls.hpp"
#include "afire/ui/afire/AfireUiControlsFactory.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace {

Afire::GameObject* FindByName(Afire::GameWorld& world, const char* name) {
    Afire::GameObject* found = nullptr;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (object != nullptr && object->GetName() == Afire::Utf8String(name)) {
            found = object;
        }
    });
    return found;
}

const Afire::GameObject* FindByName(const Afire::GameWorld& world, const char* name) {
    const Afire::GameObject* found = nullptr;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (object != nullptr && object->GetName() == Afire::Utf8String(name)) {
            found = object;
        }
    });
    return found;
}

void ExpectVec3Near(const Afire::Vector3& actual, const Afire::Vector3& expected, const float eps = 1e-4F) {
    EXPECT_NEAR(actual.x, expected.x, eps);
    EXPECT_NEAR(actual.y, expected.y, eps);
    EXPECT_NEAR(actual.z, expected.z, eps);
}

void BuildGameplayScene(Afire::GameWorld& world) {
    Afire::GameObject* root = world.CreateGameObject();
    root->GetName() = Afire::Utf8String("LevelRoot");
    root->AddComponent<Afire::TransformComponent>();

    Afire::GameObject* anchor = world.CreateGameObject();
    anchor->GetName() = Afire::Utf8String("Anchor");
    anchor->AddComponent<Afire::TransformComponent>()->SetTranslation({2.0F, 0.0F, 0.0F});
    (void)world.SetParent(anchor, root);

    Afire::GameObject* platform = world.CreateGameObject();
    platform->GetName() = Afire::Utf8String("Platform");
    platform->AddComponent<Afire::TransformComponent>()->SetTranslation({-1.0F, 0.5F, 0.0F});
    Afire::Rigidbody2DComponent* rigidbody = platform->AddComponent<Afire::Rigidbody2DComponent>();
    rigidbody->SetGravityScale(0.25F);
    rigidbody->SetVelocity({0.8F, -0.2F});
    Afire::BoxCollider2DComponent* box = platform->AddComponent<Afire::BoxCollider2DComponent>();
    box->SetHalfExtents({1.0F, 0.25F});
    box->SetCategoryBits(0x2);
    Afire::DistanceJoint2DComponent* joint = platform->AddComponent<Afire::DistanceJoint2DComponent>();
    joint->SetConnectedBody(anchor);
    joint->SetRestLength(2.5F);
    (void)world.SetParent(platform, root);

    Afire::GameObject* tilemapObject = world.CreateGameObject();
    tilemapObject->GetName() = Afire::Utf8String("GroundTilemap");
    tilemapObject->AddComponent<Afire::TransformComponent>();
    Afire::Texture2D placeholder{};
    placeholder.GetName() = Afire::Utf8String("tests/tilemap_atlas");
    const Afire::SharedPtr<Afire::Texture2D> atlas = world.Assets().RegisterTexture(
            Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(placeholder)), "tests/tilemap_atlas");
    Afire::TilemapComponent* tilemap = tilemapObject->AddComponent<Afire::TilemapComponent>(
            Afire::MakeShared<Afire::Tileset>(atlas, 8U, 8U), 4U, 4U, 1.0F, 0);
    tilemap->SetTile(0U, 1U, 1U, 2U);
    tilemap->SetTile(0U, 2U, 2U, 4U);
    tilemapObject->AddComponent<Afire::TilemapCollider2DComponent>()->SetCategoryBits(0x8);
    Afire::TilemapGameplayGridComponent* grid = tilemapObject->AddComponent<Afire::TilemapGameplayGridComponent>();
    grid->SetWalkRule(Afire::TilemapGameplayWalkRule::OccupiedWalkable);
    grid->SetAutoRebake(true);
    (void)world.SetParent(tilemapObject, root);

    Afire::GameObject* spawn = world.CreateGameObject();
    spawn->GetName() = Afire::Utf8String("PlayerSpawn");
    spawn->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 1.0F, 0.0F});
    Afire::SpawnPointComponent* spawnPoint = spawn->AddComponent<Afire::SpawnPointComponent>();
    spawnPoint->SetSpawnName("Player");
    spawnPoint->SetDefaultPrefabPath("prefabs/crate.afirescene");

    Afire::GameObject* hud = world.CreateGameObject();
    hud->GetName() = Afire::Utf8String("GameHud");
    Afire::UiCanvasComponent* canvas = hud->AddComponent<Afire::UiCanvasComponent>();
    canvas->SetSortOrder(5);
    canvas->SetModalInputCapture(true);
    Afire::Ui::AfireUiControlsFactory factory{};
    Afire::Ui::PanelDesc panelDesc{};
    panelDesc.id = Afire::Utf8String("hud_panel");
    panelDesc.title = Afire::Utf8String("Stats");
    Afire::UniquePtr<Afire::Ui::IPanel> panel = factory.CreatePanel(panelDesc);
    Afire::Ui::ButtonDesc buttonDesc{};
    buttonDesc.id = Afire::Utf8String("restart_btn");
    buttonDesc.label = Afire::Utf8String("Restart");
    panel->AddChild(Afire::UniquePtr<Afire::Ui::IUiElement>(
            static_cast<Afire::Ui::IUiElement*>(factory.CreateButton(buttonDesc).Release())));
    canvas->AdoptRoot(Afire::UniquePtr<Afire::Ui::IUiElement>(
            static_cast<Afire::Ui::IUiElement*>(panel.Release())));

    Afire::GameObject* enemy = world.CreateGameObject();
    enemy->GetName() = Afire::Utf8String("EnemyBrain");
    Afire::AiAgentComponent* agent = enemy->AddComponent<Afire::AiAgentComponent>();
    agent->SetMaxSpeed(4.0F);
    agent->SetGoapEnabled(true);
    enemy->AddComponent<Afire::PerceptionSensorComponent>()->SetSightRadius(12.0F);
}

void VerifyGameplayScene(const Afire::GameWorld& world) {
    const Afire::GameObject* root = FindByName(world, "LevelRoot");
    ASSERT_NE(root, nullptr);

    const Afire::GameObject* anchor = FindByName(world, "Anchor");
    const Afire::GameObject* platform = FindByName(world, "Platform");
    ASSERT_NE(anchor, nullptr);
    ASSERT_NE(platform, nullptr);
    ASSERT_EQ(platform->GetParent(), root);
    ASSERT_EQ(anchor->GetParent(), root);

    ExpectVec3Near(
            anchor->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation,
            {2.0F, 0.0F, 0.0F});
    ExpectVec3Near(
            platform->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation,
            {-1.0F, 0.5F, 0.0F});

    const Afire::Rigidbody2DComponent* restoredRb = platform->GetComponent<Afire::Rigidbody2DComponent>();
    ASSERT_NE(restoredRb, nullptr);
    EXPECT_FLOAT_EQ(restoredRb->GetGravityScale(), 0.25F);
    EXPECT_FLOAT_EQ(restoredRb->GetVelocity().x, 0.8F);

    const Afire::BoxCollider2DComponent* restoredBox = platform->GetComponent<Afire::BoxCollider2DComponent>();
    ASSERT_NE(restoredBox, nullptr);
    EXPECT_EQ(restoredBox->GetCategoryBits(), 0x2);

    const Afire::DistanceJoint2DComponent* restoredJoint = platform->GetComponent<Afire::DistanceJoint2DComponent>();
    ASSERT_NE(restoredJoint, nullptr);
    EXPECT_EQ(restoredJoint->GetConnectedBody(), anchor);
    EXPECT_FLOAT_EQ(restoredJoint->GetRestLength(), 2.5F);

    const Afire::GameObject* tilemapObject = FindByName(world, "GroundTilemap");
    ASSERT_NE(tilemapObject, nullptr);
    ASSERT_EQ(tilemapObject->GetParent(), root);
    const Afire::TilemapComponent* restoredTilemap = tilemapObject->GetComponent<Afire::TilemapComponent>();
    ASSERT_NE(restoredTilemap, nullptr);
    EXPECT_EQ(restoredTilemap->GetMapWidth(), 4U);
    EXPECT_EQ(restoredTilemap->GetTileCell(0U, 1U, 1U).tileId, 2U);
    EXPECT_EQ(restoredTilemap->GetTileCell(0U, 2U, 2U).tileId, 4U);
    const Afire::TilemapCollider2DComponent* restoredCollider =
            tilemapObject->GetComponent<Afire::TilemapCollider2DComponent>();
    ASSERT_NE(restoredCollider, nullptr);
    EXPECT_EQ(restoredCollider->GetCategoryBits(), 0x8);
    const Afire::TilemapGameplayGridComponent* restoredGrid =
            tilemapObject->GetComponent<Afire::TilemapGameplayGridComponent>();
    ASSERT_NE(restoredGrid, nullptr);
    EXPECT_EQ(restoredGrid->GetWalkRule(), Afire::TilemapGameplayWalkRule::OccupiedWalkable);
    EXPECT_TRUE(restoredGrid->GetAutoRebake());

    const Afire::GameObject* spawn = FindByName(world, "PlayerSpawn");
    ASSERT_NE(spawn, nullptr);
    ExpectVec3Near(
            spawn->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation,
            {0.0F, 1.0F, 0.0F});
    const Afire::SpawnPointComponent* restoredSpawn = spawn->GetComponent<Afire::SpawnPointComponent>();
    ASSERT_NE(restoredSpawn, nullptr);
    EXPECT_STREQ(restoredSpawn->GetSpawnName().CStr(), "Player");
    EXPECT_STREQ(restoredSpawn->GetDefaultPrefabPath().CStr(), "prefabs/crate.afirescene");

    const Afire::GameObject* hud = FindByName(world, "GameHud");
    ASSERT_NE(hud, nullptr);
    const Afire::UiCanvasComponent* restoredCanvas = hud->GetComponent<Afire::UiCanvasComponent>();
    ASSERT_NE(restoredCanvas, nullptr);
    EXPECT_EQ(restoredCanvas->GetSortOrder(), 5);
    EXPECT_TRUE(restoredCanvas->GetModalInputCapture());
    ASSERT_NE(restoredCanvas->GetRoot(), nullptr);
    const Afire::Ui::AfirePanel* restoredPanel =
            dynamic_cast<const Afire::Ui::AfirePanel*>(restoredCanvas->GetRoot());
    ASSERT_NE(restoredPanel, nullptr);
    EXPECT_STREQ(restoredPanel->ExportDesc().title.CStr(), "Stats");
    ASSERT_EQ(restoredPanel->GetChildren().GetSize(), 1U);

    const Afire::GameObject* enemy = FindByName(world, "EnemyBrain");
    ASSERT_NE(enemy, nullptr);
    const Afire::AiAgentComponent* restoredAgent = enemy->GetComponent<Afire::AiAgentComponent>();
    ASSERT_NE(restoredAgent, nullptr);
    EXPECT_FLOAT_EQ(restoredAgent->GetMaxSpeed(), 4.0F);
    EXPECT_TRUE(restoredAgent->IsGoapEnabled());
    const Afire::PerceptionSensorComponent* restoredSensor = enemy->GetComponent<Afire::PerceptionSensorComponent>();
    ASSERT_NE(restoredSensor, nullptr);
    EXPECT_FLOAT_EQ(restoredSensor->GetSightRadius(), 12.0F);
}

[[nodiscard]] Afire::SceneDocument CaptureAndSerializeRoundTrip(const Afire::GameWorld& source) {
    Afire::SceneSerializer serializer{};
    Afire::SceneCaptureContext captureCtx{};
    Afire::SceneDocument captured = serializer.Capture(source, captureCtx, {});
    EXPECT_GE(captured.entities.GetSize(), 6U);

    Afire::Utf8String serialized;
    EXPECT_TRUE(serializer.WriteToString(captured, serialized));
    EXPECT_NE(std::strstr(serialized.CStr(), Afire::SceneDocument::kMagic), nullptr);

    Afire::SceneDocument parsed{};
    Afire::SceneDeserializer deserializer{};
    EXPECT_TRUE(deserializer.ReadFromString(serialized.CStr(), parsed));
    EXPECT_EQ(parsed.entities.GetSize(), captured.entities.GetSize());
    return parsed;
}

}  // namespace

TEST(SceneDocumentRoundTripTest, ProgrammaticGameplaySceneRoundTrip) {
    Afire::GameWorld sourceWorld{};
    BuildGameplayScene(sourceWorld);
    const std::size_t sourceCount = sourceWorld.GetGameObjectCount();

    Afire::SceneDocument document = CaptureAndSerializeRoundTrip(sourceWorld);

    Afire::GameWorld restoredWorld{};
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = "assets";
    applyCtx.assetLoader = &restoredWorld.Assets().Loader();
    Afire::SceneDeserializer deserializer{};
    ASSERT_TRUE(deserializer.Apply(document, restoredWorld, applyCtx));

    EXPECT_EQ(restoredWorld.GetGameObjectCount(), document.entities.GetSize());
    EXPECT_EQ(restoredWorld.GetGameObjectCount(), sourceCount);
    VerifyGameplayScene(restoredWorld);
}

TEST(SceneDocumentRoundTripTest, BundledArenaSceneFileRoundTrip) {
    Afire::Utf8String scenePath(AFIRE_ASSETS_DIR);
    scenePath.AppendUtf8("/scenes/arena.afirescene");
    struct stat fileStat {};
    if (stat(scenePath.CStr(), &fileStat) != 0 || !S_ISREG(fileStat.st_mode)) {
        GTEST_SKIP() << "arena.afirescene not available";
    }

    Afire::SceneDeserializer deserializer{};
    Afire::SceneDocument original{};
    ASSERT_TRUE(deserializer.ReadFromFile(scenePath.CStr(), original));
    EXPECT_EQ(original.entities.GetSize(), 5U);
    EXPECT_STREQ(original.header.name.CStr(), "Arena");

    Afire::GameWorld firstPass{};
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = AFIRE_ASSETS_DIR;
    applyCtx.assetLoader = &firstPass.Assets().Loader();
    ASSERT_TRUE(deserializer.Apply(original, firstPass, applyCtx));
    EXPECT_EQ(firstPass.GetGameObjectCount(), 5U);

    const Afire::GameObject* spawn = FindByName(firstPass, "PlayerSpawn");
    ASSERT_NE(spawn, nullptr);
    const Afire::SpawnPointComponent* spawnPoint = spawn->GetComponent<Afire::SpawnPointComponent>();
    ASSERT_NE(spawnPoint, nullptr);
    EXPECT_STREQ(spawnPoint->GetSpawnName().CStr(), "Player");

    const Afire::GameObject* crate = FindByName(firstPass, "CrateA");
    ASSERT_NE(crate, nullptr);
    ExpectVec3Near(
            crate->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation,
            {-3.0F, 0.425F, 2.0F});

    Afire::SceneSerializer serializer{};
    Afire::SceneDocument recaptured = serializer.Capture(firstPass, {}, {});
    EXPECT_EQ(recaptured.entities.GetSize(), original.entities.GetSize());

    Afire::Utf8String serialized{};
    ASSERT_TRUE(serializer.WriteToString(recaptured, serialized));

    Afire::SceneDocument reparsed{};
    ASSERT_TRUE(deserializer.ReadFromString(serialized.CStr(), reparsed));
    EXPECT_EQ(reparsed.entities.GetSize(), original.entities.GetSize());

    Afire::GameWorld secondPass{};
    Afire::SceneApplyContext secondApplyCtx{};
    secondApplyCtx.assetsRoot = AFIRE_ASSETS_DIR;
    secondApplyCtx.assetLoader = &secondPass.Assets().Loader();
    ASSERT_TRUE(deserializer.Apply(reparsed, secondPass, secondApplyCtx));
    EXPECT_EQ(secondPass.GetGameObjectCount(), original.entities.GetSize());
    EXPECT_NE(FindByName(secondPass, "WarmLight"), nullptr);
    EXPECT_NE(FindByName(secondPass, "CrateB"), nullptr);
    EXPECT_NE(FindByName(secondPass, "Barrel"), nullptr);
}
