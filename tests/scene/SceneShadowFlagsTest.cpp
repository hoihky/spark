#include <gtest/gtest.h>

#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/TerrainComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/TerrainGeneratorSettings.hpp"
#include "afire/scene/submit/detail/SceneSubmitDetail.hpp"

namespace {

constexpr std::int32_t kDefaultFlags = Afire::kSceneShadowCastAndReceive;

}  // namespace

TEST(SceneShadowFlagsTest, TerrainAlwaysCastsWhenCastNotOverridden) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    object->AddComponent<Afire::TerrainComponent>(Afire::TerrainGeneratorSettings{}, Afire::Vector3::One);

    const std::int32_t flags = Afire::SceneSubmitDetail::ResolveDrawableShadowFlags(
            object,
            Afire::SceneMeshSlot::Custom,
            Afire::Matrix4::Identity,
            nullptr,
            0);

    EXPECT_EQ(flags & Afire::kSceneShadowCast, Afire::kSceneShadowCast);
}

TEST(SceneShadowFlagsTest, SubmergedGroundPlaneDoesNotCast) {
    Afire::Matrix4 world = Afire::Matrix4::Identity;
    world.m[13] = -5.0F;

    const std::int32_t flags = Afire::SceneSubmitDetail::ResolveDrawableShadowFlags(
            nullptr,
            Afire::SceneMeshSlot::GroundPlane,
            world,
            nullptr,
            kDefaultFlags);

    EXPECT_EQ(flags & Afire::kSceneShadowCast, 0);
    EXPECT_EQ(flags & Afire::kSceneShadowReceive, Afire::kSceneShadowReceive);
}

TEST(SceneShadowFlagsTest, MaterialCastOverrideWinsOverHeuristics) {
    Afire::Matrix4 world = Afire::Matrix4::Identity;
    world.m[13] = -5.0F;

    Afire::MaterialComponent material{};
    material.SetShadowCastOverride(true);

    const std::int32_t flags = Afire::SceneSubmitDetail::ResolveDrawableShadowFlags(
            nullptr,
            Afire::SceneMeshSlot::GroundPlane,
            world,
            &material,
            kDefaultFlags);

    EXPECT_EQ(flags & Afire::kSceneShadowCast, Afire::kSceneShadowCast);
}

TEST(SceneShadowFlagsTest, MaterialCanDisableReceive) {
    Afire::MaterialComponent material{};
    material.SetShadowReceiveOverride(false);

    Afire::Matrix4 world = Afire::Matrix4::Identity;
    world.m[13] = 4.0F;  // above underwater-cube heuristic (Y < 1)

    const std::int32_t flags = Afire::SceneSubmitDetail::ResolveDrawableShadowFlags(
            nullptr,
            Afire::SceneMeshSlot::UnitCube,
            world,
            &material,
            kDefaultFlags);

    EXPECT_EQ(flags & Afire::kSceneShadowReceive, 0);
    EXPECT_EQ(flags & Afire::kSceneShadowCast, Afire::kSceneShadowCast);
}
