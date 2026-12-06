#include <gtest/gtest.h>

#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/shadow/PunctualShadowSelection.hpp"

namespace {

Spark::ScenePointLight MakePoint(
        const Spark::Vector3& pos,
        const bool castsShadow,
        const std::int32_t shadowPriority,
        const float intensity = 2.0F) {
    Spark::ScenePointLight light{};
    light.positionWorld = pos;
    light.castsShadow = castsShadow;
    light.shadowPriority = shadowPriority;
    light.intensity = intensity;
    light.color = Spark::Vector3{1.0F, 1.0F, 1.0F};
    light.range = 16.0F;
    return light;
}

}  // namespace

TEST(PunctualShadowSelectionTest, PointShadowsPreferHigherPriorityOverHeuristic) {
    Spark::SceneRenderParams scene{};
    scene.cameraPositionWorld = Spark::Vector3{};
    scene.pointLights.PushBack(MakePoint(Spark::Vector3{2.0F, 0.0F, 0.0F}, true, 0, 8.0F));
    scene.pointLights.PushBack(MakePoint(Spark::Vector3{2.0F, 0.0F, 0.0F}, true, 0, 8.0F));
    scene.pointLights.PushBack(MakePoint(Spark::Vector3{500.0F, 0.0F, 0.0F}, true, 100, 0.5F));

    const std::vector<std::size_t> picked = Spark::SelectPointShadowLightIndices(scene);

    ASSERT_EQ(picked.size(), 2U);
    EXPECT_EQ(picked[0], 2U);
    EXPECT_TRUE(picked[1] == 0U || picked[1] == 1U);
}

TEST(PunctualShadowSelectionTest, SpotShadowsTieBreakWithHeuristicWhenPriorityEqual) {
    Spark::SceneRenderParams scene{};
    scene.cameraPositionWorld = Spark::Vector3{};
    Spark::SceneSpotLight near{};
    near.positionWorld = Spark::Vector3{4.0F, 0.0F, 0.0F};
    near.castsShadow = true;
    near.shadowPriority = 1;
    near.intensity = 30.0F;
    near.color = Spark::Vector3{1.0F, 1.0F, 1.0F};

    Spark::SceneSpotLight farHigh{};
    farHigh.positionWorld = Spark::Vector3{80.0F, 0.0F, 0.0F};
    farHigh.castsShadow = true;
    farHigh.shadowPriority = 1;
    farHigh.intensity = 1.0F;
    farHigh.color = Spark::Vector3{1.0F, 1.0F, 1.0F};

    scene.spotLights.PushBack(farHigh);
    scene.spotLights.PushBack(near);

    const std::vector<std::size_t> picked = Spark::SelectSpotShadowLightIndices(scene, 1U);

    ASSERT_EQ(picked.size(), 1U);
    EXPECT_EQ(picked[0], 1U);
}

TEST(PunctualShadowSelectionTest, IgnoresLightsWithoutCastShadow) {
    Spark::SceneRenderParams scene{};
    scene.cameraPositionWorld = Spark::Vector3{};
    scene.pointLights.PushBack(MakePoint(Spark::Vector3{1.0F, 0.0F, 0.0F}, false, 1000, 99.0F));
    scene.pointLights.PushBack(MakePoint(Spark::Vector3{2.0F, 0.0F, 0.0F}, true, 0, 1.0F));

    const std::vector<std::size_t> picked = Spark::SelectPointShadowLightIndices(scene);

    ASSERT_EQ(picked.size(), 1U);
    EXPECT_EQ(picked[0], 1U);
}