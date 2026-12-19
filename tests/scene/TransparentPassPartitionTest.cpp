#include <gtest/gtest.h>

#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/scene/VulkanSceneOpaqueSnapshot.hpp"
#include "afire/scene/submit/SceneDrawListSorter.hpp"
#include "afire/scene/submit/SceneRenderQueue.hpp"

namespace {

constexpr Afire::Vector3 kCam{0.0F, 0.0F, 0.0F};

[[nodiscard]] float SquaredDistanceFromCamera(const Afire::SceneDrawItem& item, const Afire::Vector3& camera) noexcept {
    const float dx = item.model.m[12] - camera.x;
    const float dy = item.model.m[13] - camera.y;
    const float dz = item.model.m[14] - camera.z;
    return dx * dx + dy * dy + dz * dz;
}

void SetTranslation(Afire::SceneDrawItem& item, const float x, const float y, const float z) noexcept {
    item.model = Afire::Matrix4::Translation({x, y, z});
}

}  // namespace

/**
 * CPU contract for the 3D transparency stack:
 *
 * 1. Opaque HDR pass (<c>params.draws</c>)
 * 2. Opaque snapshot when <c>waterDraws</c>, <c>transparentDraws</c>, or <c>decals</c> non-empty (bindings 13/14)
 * 3. <c>waterDraws</c> (SSR / refraction use depth scratch)
 * 4. <c>transparentDraws</c> (alpha + transmission sample binding 13 — water must run before glass)
 *
 * These tests lock partition + sort behavior so pass-order refactors do not silently break transmission.
 */

TEST(TransparentPassPartitionTest, OpaqueSnapshotRequiredWhenWaterTransparentOrDecals) {
    EXPECT_FALSE(Afire::VulkanSceneOpaqueSnapshot::IsRequired(false, false, false));
    EXPECT_TRUE(Afire::VulkanSceneOpaqueSnapshot::IsRequired(true, false, false));
    EXPECT_TRUE(Afire::VulkanSceneOpaqueSnapshot::IsRequired(false, true, false));
    EXPECT_TRUE(Afire::VulkanSceneOpaqueSnapshot::IsRequired(false, false, true));
    EXPECT_TRUE(Afire::VulkanSceneOpaqueSnapshot::IsRequired(true, true, true));
}

TEST(TransparentPassPartitionTest, OpacityBelowOneRoutesToTransparentPass) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem faded{};
    faded.opacity = 0.5F;
    Afire::SceneDrawItem solid{};
    solid.opacity = 1.0F;

    items.PushBack(faded);
    items.PushBack(solid);

    Afire::SceneRenderParams params{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    ASSERT_EQ(params.draws.GetSize(), 1U);
    ASSERT_EQ(params.transparentDraws.GetSize(), 1U);
    EXPECT_FLOAT_EQ(params.draws[0].opacity, 1.0F);
    EXPECT_FLOAT_EQ(params.transparentDraws[0].opacity, 0.5F);
    EXPECT_EQ(params.transparentDraws[0].renderQueue, Afire::SceneRenderQueue::Transparent);
}

TEST(TransparentPassPartitionTest, OpacityEpsilonBoundary) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem atThreshold{};
    atThreshold.opacity = 0.999F;
    Afire::SceneDrawItem barelyFaded{};
    barelyFaded.opacity = 0.998F;

    items.PushBack(atThreshold);
    items.PushBack(barelyFaded);

    Afire::SceneRenderParams params{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    EXPECT_EQ(params.draws.GetSize(), 1U);
    EXPECT_EQ(params.transparentDraws.GetSize(), 1U);
    EXPECT_FLOAT_EQ(params.draws[0].opacity, 0.999F);
    EXPECT_FLOAT_EQ(params.transparentDraws[0].opacity, 0.998F);
}

TEST(TransparentPassPartitionTest, AlphaBlendRoutesDespiteFullOpacity) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem blend{};
    blend.opacity = 1.0F;
    blend.alphaBlend = true;

    items.PushBack(blend);

    Afire::SceneRenderParams params{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    ASSERT_EQ(params.draws.GetSize(), 0U);
    ASSERT_EQ(params.transparentDraws.GetSize(), 1U);
    EXPECT_TRUE(params.transparentDraws[0].alphaBlend);
}

TEST(TransparentPassPartitionTest, TransmissionRoutesDespiteFullOpacity) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem glass{};
    glass.opacity = 1.0F;
    glass.gltfExtensions.transmissionFactor = 0.35F;

    Afire::SceneDrawItem sheetBelowCutoff{};
    sheetBelowCutoff.opacity = 1.0F;
    sheetBelowCutoff.gltfExtensions.transmissionFactor = 0.01F;

    items.PushBack(glass);
    items.PushBack(sheetBelowCutoff);

    Afire::SceneRenderParams params{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    ASSERT_EQ(params.draws.GetSize(), 1U);
    ASSERT_EQ(params.transparentDraws.GetSize(), 1U);
    EXPECT_GT(params.transparentDraws[0].gltfExtensions.transmissionFactor, 0.01F);
    EXPECT_LE(params.draws[0].gltfExtensions.transmissionFactor, 0.01F);
}

TEST(TransparentPassPartitionTest, SkyDrawsStayInOpaqueList) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem sky{};
    sky.skyMode = Afire::SceneSkyMode::Dome;
    sky.opacity = 0.2F;
    sky.alphaBlend = true;

    items.PushBack(sky);

    Afire::SceneRenderParams params{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    ASSERT_EQ(params.draws.GetSize(), 1U);
    EXPECT_EQ(params.transparentDraws.GetSize(), 0U);
}

TEST(TransparentPassPartitionTest, OpaqueDrawOrderPreservedAcrossPartition) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem first{};
    first.mesh = Afire::SceneMeshSlot::GroundPlane;
    first.opacity = 1.0F;
    Afire::SceneDrawItem second{};
    second.mesh = Afire::SceneMeshSlot::UnitCube;
    second.opacity = 1.0F;
    Afire::SceneDrawItem third{};
    third.mesh = Afire::SceneMeshSlot::Custom;
    third.opacity = 0.5F;

    items.PushBack(second);
    items.PushBack(first);
    items.PushBack(third);

    Afire::SceneDrawListSorter::StableSortOpaqueDraws(items);

    Afire::SceneRenderParams params{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    ASSERT_EQ(params.draws.GetSize(), 2U);
    EXPECT_EQ(params.draws[0].mesh, Afire::SceneMeshSlot::GroundPlane);
    EXPECT_EQ(params.draws[1].mesh, Afire::SceneMeshSlot::UnitCube);
    ASSERT_EQ(params.transparentDraws.GetSize(), 1U);
    EXPECT_EQ(params.transparentDraws[0].mesh, Afire::SceneMeshSlot::Custom);
}

TEST(TransparentPassPartitionTest, BackToFrontSortUsesSquaredDistance) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem nearGlass{};
    nearGlass.opacity = 0.6F;
    SetTranslation(nearGlass, 0.0F, 0.0F, -3.0F);

    Afire::SceneDrawItem farGlass{};
    farGlass.opacity = 0.6F;
    SetTranslation(farGlass, 0.0F, 0.0F, -30.0F);

    items.PushBack(nearGlass);
    items.PushBack(farGlass);

    Afire::SceneRenderParams params{};
    params.transparentSortMode = Afire::SceneTransparentSortMode::BackToFrontByDepth;
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    ASSERT_EQ(params.transparentDraws.GetSize(), 2U);
    const float dist0 = SquaredDistanceFromCamera(params.transparentDraws[0], kCam);
    const float dist1 = SquaredDistanceFromCamera(params.transparentDraws[1], kCam);
    EXPECT_GT(dist0, dist1);
    EXPECT_NEAR(params.transparentDraws[0].model.m[14], -30.0F, 1.0e-5F);
    EXPECT_NEAR(params.transparentDraws[1].model.m[14], -3.0F, 1.0e-5F);
}

TEST(TransparentPassPartitionTest, TransparentSortNoneKeepsSubmissionOrder) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem first{};
    first.opacity = 0.5F;
    SetTranslation(first, 0.0F, 0.0F, -3.0F);
    Afire::SceneDrawItem second{};
    second.opacity = 0.5F;
    SetTranslation(second, 0.0F, 0.0F, -30.0F);

    items.PushBack(first);
    items.PushBack(second);

    Afire::SceneRenderParams params{};
    params.transparentSortMode = Afire::SceneTransparentSortMode::None;
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    ASSERT_EQ(params.transparentDraws.GetSize(), 2U);
    EXPECT_NEAR(params.transparentDraws[0].model.m[14], -3.0F, 1.0e-5F);
    EXPECT_NEAR(params.transparentDraws[1].model.m[14], -30.0F, 1.0e-5F);
}

TEST(TransparentPassPartitionTest, TransmissionAndFadeInSameTransparentList) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem transmission{};
    transmission.opacity = 1.0F;
    transmission.gltfExtensions.transmissionFactor = 0.8F;
    SetTranslation(transmission, 4.0F, 0.0F, -10.0F);

    Afire::SceneDrawItem fade{};
    fade.opacity = 0.3F;
    SetTranslation(fade, -4.0F, 0.0F, -10.0F);

    items.PushBack(fade);
    items.PushBack(transmission);

    Afire::SceneRenderParams params{};
    params.transparentSortMode = Afire::SceneTransparentSortMode::BackToFrontByDepth;
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, kCam);

    ASSERT_EQ(params.draws.GetSize(), 0U);
    ASSERT_EQ(params.transparentDraws.GetSize(), 2U);
    EXPECT_GT(params.transparentDraws[0].gltfExtensions.transmissionFactor, 0.01F);
    EXPECT_LT(params.transparentDraws[1].opacity, 0.999F);
    EXPECT_GT(
            SquaredDistanceFromCamera(params.transparentDraws[0], kCam),
            SquaredDistanceFromCamera(params.transparentDraws[1], kCam));
}