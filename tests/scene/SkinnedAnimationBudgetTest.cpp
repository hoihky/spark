#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/submit/SkinnedAnimationService.hpp"

#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

}  // namespace

TEST(SkinnedAnimationBudgetTest, PaletteUpdateCapFallsBackToBindPose) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));
    ASSERT_TRUE(static_cast<bool>(asset.mesh));

    Afire::GameObject* first = world.CreateGameObject();
    Afire::GameObject* second = world.CreateGameObject();
    first->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    second->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 2U, 1.0F);
    auto* meshA = first->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);
    auto* meshB = second->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);

    Afire::SkinnedAnimationService& service = world.GetSkinnedAnimationService();
    service.ResetPolicyToDefaults();
    service.GetBudget().SetMaxPaletteUpdatesPerFrame(1);
    service.GetBudget().SetMaxSkinnedDrawsPerFrame(4);
    service.GetPaletteCache().SetEnabled(false);
    service.BeginSubmitFrame(1);

    Afire::Array<Afire::Matrix4> paletteA;
    Afire::Array<Afire::Matrix4> paletteB;
    EXPECT_TRUE(service.TryResolvePalette(*meshA, first->GetComponent<Afire::AnimatorComponent>(), paletteA, 128));
    EXPECT_TRUE(service.TryResolvePalette(*meshB, second->GetComponent<Afire::AnimatorComponent>(), paletteB, 128));

    EXPECT_EQ(service.GetBudget().GetPaletteUpdatesUsed(), 1U);
    EXPECT_EQ(service.GetBudget().GetPaletteFallbacksToBindPose(), 1U);
    EXPECT_EQ(service.GetBudget().GetSkinnedDrawsSubmitted(), 2U);
}

TEST(SkinnedAnimationBudgetTest, SkinnedDrawCapSkipsExtraCharacters) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));
    ASSERT_TRUE(static_cast<bool>(asset.mesh));

    Afire::GameObject* first = world.CreateGameObject();
    Afire::GameObject* second = world.CreateGameObject();
    first->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    second->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    auto* meshA = first->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);
    auto* meshB = second->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);

    Afire::SkinnedAnimationService& service = world.GetSkinnedAnimationService();
    service.ResetPolicyToDefaults();
    service.GetBudget().SetMaxPaletteUpdatesPerFrame(8);
    service.GetBudget().SetMaxSkinnedDrawsPerFrame(1);
    service.GetPaletteCache().SetEnabled(false);
    service.BeginSubmitFrame(2);

    Afire::Array<Afire::Matrix4> paletteA;
    Afire::Array<Afire::Matrix4> paletteB;
    EXPECT_TRUE(service.TryResolvePalette(*meshA, first->GetComponent<Afire::AnimatorComponent>(), paletteA, 128));
    EXPECT_FALSE(service.TryResolvePalette(*meshB, second->GetComponent<Afire::AnimatorComponent>(), paletteB, 128));
    EXPECT_EQ(service.GetBudget().GetSkinnedDrawsSubmitted(), 1U);
}

TEST(SkinnedAnimationBudgetTest, SharedSkeletonUsesPaletteCacheHit) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));
    ASSERT_TRUE(static_cast<bool>(asset.mesh));

    Afire::GameObject* first = world.CreateGameObject();
    Afire::GameObject* second = world.CreateGameObject();
    auto* animA = first->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    auto* animB = second->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    animA->SetTimeSeconds(0.2F);
    animB->SetTimeSeconds(0.2F);
    auto* meshA = first->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);
    auto* meshB = second->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);

    Afire::SkinnedAnimationService& service = world.GetSkinnedAnimationService();
    service.ResetPolicyToDefaults();
    service.GetBudget().SetMaxPaletteUpdatesPerFrame(1);
    service.GetPaletteCache().SetEnabled(true);
    service.BeginSubmitFrame(3);

    Afire::Array<Afire::Matrix4> paletteA;
    Afire::Array<Afire::Matrix4> paletteB;
    EXPECT_TRUE(service.TryResolvePalette(*meshA, animA, paletteA, 128));
    EXPECT_TRUE(service.TryResolvePalette(*meshB, animB, paletteB, 128));

    EXPECT_EQ(service.GetBudget().GetPaletteUpdatesUsed(), 1U);
    EXPECT_EQ(service.GetPaletteCache().GetHitsThisFrame(), 1U);
    EXPECT_EQ(service.GetBudget().GetPaletteCacheHits(), 1U);
}
