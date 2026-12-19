#include <gtest/gtest.h>

#include "afire/animation/SkeletonPaletteCache.hpp"
#include "afire/animation/SkeletonPaletteCacheKey.hpp"
#include "afire/config.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <cmath>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

[[nodiscard]] bool PalettesEqual(
        const Afire::Array<Afire::Matrix4>& a,
        const Afire::Array<Afire::Matrix4>& b) {
    if (a.GetSize() != b.GetSize()) {
        return false;
    }
    for (std::size_t i = 0; i < a.GetSize(); ++i) {
        for (int k = 0; k < 16; ++k) {
            if (std::fabs(a[i].m[k] - b[i].m[k]) > 1.0e-4F) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace

TEST(SkeletonPaletteCacheTest, IdenticalPlaybackSharesPalette) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));

    Afire::GameObject* first = world.CreateGameObject();
    Afire::GameObject* second = world.CreateGameObject();
    auto* animA = first->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    auto* animB = second->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    animA->SetTimeSeconds(0.25F);
    animB->SetTimeSeconds(0.25F);

    Afire::SkeletonPaletteCache cache{};
    cache.SetQuantizationHz(30.0F);
    cache.BeginFrame(1);

    Afire::SkeletonPaletteCacheKey key{};
    key.CaptureFromAnimator(*animA, cache.GetQuantizationHz());

    Afire::Array<Afire::Matrix4> paletteA;
    paletteA.Resize(asset.skeleton->GetJointCount());
    animA->ComputeJointPalette(paletteA.GetData(), Afire::Skeleton::MaxJoints);
    cache.Store(key, paletteA);

    Afire::Array<Afire::Matrix4> paletteB;
    EXPECT_TRUE(cache.TryCopy(key, paletteB));
    EXPECT_TRUE(PalettesEqual(paletteA, paletteB));
}

TEST(SkeletonPaletteCacheTest, DifferentQuantizedTimeMissesCache) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));

    Afire::GameObject* first = world.CreateGameObject();
    Afire::GameObject* second = world.CreateGameObject();
    auto* animA = first->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    auto* animB = second->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
    animA->SetTimeSeconds(0.10F);
    animB->SetTimeSeconds(0.90F);

    Afire::SkeletonPaletteCache cache{};
    cache.SetQuantizationHz(2.0F);
    cache.BeginFrame(2);

    Afire::SkeletonPaletteCacheKey keyA{};
    keyA.CaptureFromAnimator(*animA, cache.GetQuantizationHz());
    Afire::SkeletonPaletteCacheKey keyB{};
    keyB.CaptureFromAnimator(*animB, cache.GetQuantizationHz());
    EXPECT_FALSE(keyA.Matches(keyB));

    Afire::Array<Afire::Matrix4> paletteA;
    paletteA.Resize(asset.skeleton->GetJointCount());
    animA->ComputeJointPalette(paletteA.GetData(), Afire::Skeleton::MaxJoints);
    cache.Store(keyA, paletteA);

    Afire::Array<Afire::Matrix4> paletteB;
    EXPECT_FALSE(cache.TryCopy(keyB, paletteB));
}
