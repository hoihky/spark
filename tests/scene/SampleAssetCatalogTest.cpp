#include <gtest/gtest.h>

#include "afire/animation/LocomotionClipSet.hpp"
#include "afire/config.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <cmath>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

void ExpectClipNamed(const Afire::Skeleton& skeleton, const std::uint32_t clipIndex, const char* expectedName) {
    ASSERT_LT(clipIndex, skeleton.GetClipCount());
    EXPECT_STRCASEEQ(skeleton.GetClipName(clipIndex).CStr(), expectedName);
}

TEST(SampleAssetCatalogTest, FoxMatchesDocumentedClips) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));
    EXPECT_EQ(asset.skeleton->GetJointCount(), 24U);
    EXPECT_EQ(asset.skeleton->GetClipCount(), 3U);
    EXPECT_EQ(asset.walkClipIndex, 1U);

    ExpectClipNamed(*asset.skeleton, 0, "Survey");
    ExpectClipNamed(*asset.skeleton, 1, "Walk");
    ExpectClipNamed(*asset.skeleton, 2, "Run");
    EXPECT_GT(asset.skeleton->GetClipDuration(1), 0.5F);

    const Afire::LocomotionClipSet clips =
            Afire::ResolveLocomotionClipsFromSkeleton(*asset.skeleton, asset.walkClipIndex);
    EXPECT_EQ(clips.idle, 0U);
    EXPECT_EQ(clips.walk, 1U);
    EXPECT_EQ(clips.run, 2U);
}

TEST(SampleAssetCatalogTest, CesiumManMatchesDocumentedClips) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/CesiumMan.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "CesiumMan.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));
    EXPECT_EQ(asset.skeleton->GetJointCount(), 19U);
    EXPECT_EQ(asset.skeleton->GetClipCount(), 1U);
    EXPECT_EQ(asset.walkClipIndex, 0U);
    EXPECT_GT(asset.skeleton->GetClipDuration(0), 0.1F);

    const Afire::LocomotionClipSet clips =
            Afire::ResolveLocomotionClipsFromSkeleton(*asset.skeleton, asset.walkClipIndex);
    EXPECT_EQ(clips.walk, 0U);
    EXPECT_EQ(clips.run, Afire::kInvalidAnimClipIndex);
}

}  // namespace
