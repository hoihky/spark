#include <gtest/gtest.h>

#include <cstddef>

#include "afire/ecs/components/water/WaterBodyComponent.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/scene/VulkanWaterPushConstants.hpp"
#include "afire/render/scene/WaterPushConstantsBuilder.hpp"
#include "afire/scene/water/WaterRenderingProfile.hpp"
#include "afire/scene/water/WaterScreenSpaceReflectionSettings.hpp"

namespace {

Afire::ResolvedWaterScreenSpaceReflection ResolveDefault(const Afire::WaterScreenSpaceReflectionSettings& body) {
    return Afire::ResolveWaterScreenSpaceReflection(body, Afire::WaterRenderingProfile::Default);
}

}  // namespace

TEST(WaterScreenSpaceReflectionTest, DefaultSettingsAreEnabled) {
    const Afire::WaterScreenSpaceReflectionSettings settings{};
    EXPECT_TRUE(settings.IsEnabled());
    EXPECT_EQ(settings.GetMaxSteps(), Afire::WaterScreenSpaceReflectionSettings::kDefaultMaxSteps);
    EXPECT_FLOAT_EQ(settings.GetMaxRayDistance(), Afire::WaterScreenSpaceReflectionSettings::kDefaultMaxRayDistance);
}

TEST(WaterScreenSpaceReflectionTest, WaterBodyComponentExposesSsrSettings) {
    Afire::WaterBodyComponent water{};
    EXPECT_TRUE(water.GetSsrSettings().IsEnabled());
    water.SetSsrEnabled(false);
    EXPECT_FALSE(water.GetSsrSettings().IsEnabled());
}

TEST(WaterScreenSpaceReflectionTest, PushConstantsPackSsrFields) {
    Afire::SceneWaterDraw draw{};
    draw.ssrSettings.SetEnabled(true);
    draw.ssrSettings.SetMaxSteps(16);
    draw.ssrSettings.SetMaxRayDistance(32.0F);
    draw.ssrSettings.SetThickness(0.2F);
    draw.ssrSettings.SetStrength(0.75F);
    draw.resolvedSsr = ResolveDefault(draw.ssrSettings);

    const Afire::WaterPushConstants push = Afire::WaterPushConstantsBuilder(draw).Get();
    EXPECT_FLOAT_EQ(push.ssrEnabled, 1.0F);
    EXPECT_EQ(push.ssrMaxSteps, 16);
    EXPECT_FLOAT_EQ(push.ssrMaxRayDistance, 32.0F);
    EXPECT_FLOAT_EQ(push.ssrThickness, 0.2F);
    EXPECT_FLOAT_EQ(push.ssrStrength, 0.75F);
    EXPECT_FLOAT_EQ(push.ssrHalfRes, 0.0F);
}

TEST(WaterScreenSpaceReflectionTest, MinSpecProfileDisablesSsr) {
    Afire::WaterScreenSpaceReflectionSettings body{};
    body.SetEnabled(true);
    const Afire::ResolvedWaterScreenSpaceReflection resolved =
            Afire::ResolveWaterScreenSpaceReflection(body, Afire::WaterRenderingProfile::MinSpec);
    EXPECT_FALSE(resolved.enabled);
    EXPECT_EQ(resolved.maxSteps, 0);
}

TEST(WaterScreenSpaceReflectionTest, BalancedProfileHalfResAndCapsSteps) {
    Afire::WaterScreenSpaceReflectionSettings body{};
    body.SetMaxSteps(24);
    const Afire::ResolvedWaterScreenSpaceReflection resolved =
            Afire::ResolveWaterScreenSpaceReflection(body, Afire::WaterRenderingProfile::Balanced);
    EXPECT_TRUE(resolved.enabled);
    EXPECT_TRUE(resolved.halfRes);
    EXPECT_EQ(resolved.maxSteps, 12);
}

TEST(WaterScreenSpaceReflectionTest, GpuLayoutOffsets) {
    EXPECT_EQ(sizeof(Afire::WaterPushConstants), 316U);
    EXPECT_EQ(offsetof(Afire::WaterPushConstants, ssrEnabled), 280U);
    EXPECT_EQ(offsetof(Afire::WaterPushConstants, ssrMaxSteps), 296U);
    EXPECT_EQ(offsetof(Afire::WaterPushConstants, ssrHorizonFadeEnd), 308U);
    EXPECT_EQ(offsetof(Afire::WaterPushConstants, ssrHalfRes), 312U);
}
