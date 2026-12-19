#include <gtest/gtest.h>

#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/shadow/PunctualShadowSelection.hpp"

namespace {

Afire::ScenePointLight MakePoint(
        const Afire::Vector3& pos,
        const bool castsShadow,
        const std::int32_t shadowPriority,
        const float intensity = 2.0F) {
    Afire::ScenePointLight light{};
    light.positionWorld = pos;
    light.castsShadow = castsShadow;
    light.shadowPriority = shadowPriority;
    light.intensity = intensity;
    light.color = Afire::Vector3{1.0F, 1.0F, 1.0F};
    light.range = 16.0F;
    return light;
}

}  // namespace

TEST(PunctualShadowSelectionTest, PointShadowsPreferHigherPriorityOverHeuristic) {
    Afire::SceneRenderParams scene{};
    scene.cameraPositionWorld = Afire::Vector3{};
    scene.pointLights.PushBack(MakePoint(Afire::Vector3{2.0F, 0.0F, 0.0F}, true, 0, 8.0F));
    scene.pointLights.PushBack(MakePoint(Afire::Vector3{2.0F, 0.0F, 0.0F}, true, 0, 8.0F));
    scene.pointLights.PushBack(MakePoint(Afire::Vector3{500.0F, 0.0F, 0.0F}, true, 100, 0.5F));

    const std::vector<std::size_t> picked = Afire::SelectPointShadowLightIndices(scene);

    ASSERT_EQ(picked.size(), 2U);
    EXPECT_EQ(picked[0], 2U);
    EXPECT_TRUE(picked[1] == 0U || picked[1] == 1U);
}

TEST(PunctualShadowSelectionTest, SpotShadowsTieBreakWithHeuristicWhenPriorityEqual) {
    Afire::SceneRenderParams scene{};
    scene.cameraPositionWorld = Afire::Vector3{};
    Afire::SceneSpotLight near{};
    near.positionWorld = Afire::Vector3{4.0F, 0.0F, 0.0F};
    near.castsShadow = true;
    near.shadowPriority = 1;
    near.intensity = 30.0F;
    near.color = Afire::Vector3{1.0F, 1.0F, 1.0F};

    Afire::SceneSpotLight farHigh{};
    farHigh.positionWorld = Afire::Vector3{80.0F, 0.0F, 0.0F};
    farHigh.castsShadow = true;
    farHigh.shadowPriority = 1;
    farHigh.intensity = 1.0F;
    farHigh.color = Afire::Vector3{1.0F, 1.0F, 1.0F};

    scene.spotLights.PushBack(farHigh);
    scene.spotLights.PushBack(near);

    const std::vector<std::size_t> picked = Afire::SelectSpotShadowLightIndices(scene, 1U);

    ASSERT_EQ(picked.size(), 1U);
    EXPECT_EQ(picked[0], 1U);
}

TEST(PunctualShadowSelectionTest, IgnoresLightsWithoutCastShadow) {
    Afire::SceneRenderParams scene{};
    scene.cameraPositionWorld = Afire::Vector3{};
    scene.pointLights.PushBack(MakePoint(Afire::Vector3{1.0F, 0.0F, 0.0F}, false, 1000, 99.0F));
    scene.pointLights.PushBack(MakePoint(Afire::Vector3{2.0F, 0.0F, 0.0F}, true, 0, 1.0F));

    const std::vector<std::size_t> picked = Afire::SelectPointShadowLightIndices(scene);

    ASSERT_EQ(picked.size(), 1U);
    EXPECT_EQ(picked[0], 1U);
}