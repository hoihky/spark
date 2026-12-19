#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/water/WaterBodyComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/submit/SceneSubmit.hpp"
#include "afire/scene/submit/SceneWaterSubmit.hpp"

namespace {

Afire::GameObject& AddWaterBody(Afire::GameWorld& world, float worldX) {
    Afire::GameObject* object = world.CreateGameObject();
    EXPECT_TRUE(object != nullptr);
    if (Afire::TransformComponent* transform = object->GetComponent<Afire::TransformComponent>()) {
        transform->SetTranslation({worldX, 0.0F, 0.0F});
    }
    Afire::WaterBodyComponent* water = object->AddComponent<Afire::WaterBodyComponent>();
    water->OnAttach(*object);
    return *object;
}

}  // namespace

TEST(SceneWaterSubmitTest, WaterBodyReceivesDirectionalShadowsByDefault) {
    Afire::GameWorld world{};
    AddWaterBody(world, 0.0F);

    Afire::SceneRenderParams params{};
    params.directionalShadowsEnabled = true;
    params.shadowsReceiveByDefault = true;
    const auto findTex = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*, Afire::Vector2*) -> std::int32_t {
        return -1;
    };

    Afire::SceneWaterSubmit{}.SubmitFromWorld(
            world, Afire::Matrix4::Identity, {0.0F, 0.0F, 0.0F}, params, findTex, nullptr);

    EXPECT_EQ(params.waterDraws.GetSize(), 1U);
    EXPECT_EQ(params.waterDraws[0].item.shadowFlags, Afire::kSceneShadowReceive);
    EXPECT_EQ(params.waterDraws[0].item.shadowFlags & Afire::kSceneShadowCast, 0);
    EXPECT_FALSE(params.waterDraws[0].item.doubleSided);
    EXPECT_EQ(params.waterDraws[0].item.mesh, Afire::SceneMeshSlot::Custom);
}

TEST(SceneWaterSubmitTest, WaterBodySkipsShadowReceiveWhenDisabled) {
    Afire::GameWorld world{};
    AddWaterBody(world, 0.0F);

    Afire::SceneRenderParams params{};
    params.directionalShadowsEnabled = false;
    const auto findTex = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*, Afire::Vector2*) -> std::int32_t {
        return -1;
    };

    Afire::SceneWaterSubmit{}.SubmitFromWorld(
            world, Afire::Matrix4::Identity, {0.0F, 0.0F, 0.0F}, params, findTex, nullptr);

    EXPECT_EQ(params.waterDraws.GetSize(), 1U);
    EXPECT_EQ(params.waterDraws[0].item.shadowFlags, 0);
}

TEST(SceneWaterSubmitTest, WaterMaterialCanDisableShadowReceive) {
    Afire::GameWorld world{};
    Afire::GameObject& object = AddWaterBody(world, 0.0F);
    Afire::MaterialComponent* material = object.AddComponent<Afire::MaterialComponent>();
    material->SetShadowReceiveOverride(false);

    Afire::SceneRenderParams params{};
    params.directionalShadowsEnabled = true;
    params.shadowsReceiveByDefault = true;
    const auto findTex = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*, Afire::Vector2*) -> std::int32_t {
        return -1;
    };

    Afire::SceneWaterSubmit{}.SubmitFromWorld(
            world, Afire::Matrix4::Identity, {0.0F, 0.0F, 0.0F}, params, findTex, nullptr);

    EXPECT_EQ(params.waterDraws.GetSize(), 1U);
    EXPECT_EQ(params.waterDraws[0].item.shadowFlags, 0);
}

TEST(SceneWaterSubmitTest, WaterDrawsSortFartherFirst) {
    Afire::GameWorld world{};
    AddWaterBody(world, 0.0F);
    AddWaterBody(world, 40.0F);

    Afire::SceneRenderParams params{};
    const auto findTex = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*, Afire::Vector2*) -> std::int32_t {
        return -1;
    };

    Afire::SceneWaterSubmit{}.SubmitFromWorld(
            world, Afire::Matrix4::Identity, {0.0F, 0.0F, 0.0F}, params, findTex, nullptr);

    EXPECT_EQ(params.waterDraws.GetSize(), 2U);
    EXPECT_GE(params.waterDraws[0].sortDepth, params.waterDraws[1].sortDepth);
}

TEST(SceneWaterSubmitTest, OpaquePartitionExcludesWaterMeshes) {
    Afire::GameWorld world{};
    AddWaterBody(world, 0.0F);

    Afire::Array<Afire::SceneDrawItem> drawList;
    Afire::SceneDrawItem cube{};
    cube.mesh = Afire::SceneMeshSlot::UnitCube;
    drawList.PushBack(cube);

    Afire::SceneRenderParams params{};
    Afire::PartitionSortedDrawItemsIntoSceneParams(drawList, params, {0.0F, 0.0F, 0.0F});

    const auto findTex = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*, Afire::Vector2*) -> std::int32_t {
        return -1;
    };
    Afire::SceneWaterSubmit{}.SubmitFromWorld(
            world, Afire::Matrix4::Identity, {0.0F, 0.0F, 0.0F}, params, findTex, nullptr);

    EXPECT_EQ(params.draws.GetSize(), 1U);
    EXPECT_EQ(params.waterDraws.GetSize(), 1U);
    EXPECT_EQ(params.draws[0].mesh, Afire::SceneMeshSlot::UnitCube);
}
