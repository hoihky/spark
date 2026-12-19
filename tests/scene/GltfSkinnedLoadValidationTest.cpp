#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/assets/gltf/GltfSkinnedLoadValidator.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <cmath>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

[[nodiscard]] bool MatrixHasFiniteEntries(const Afire::Matrix4& matrix) {
    for (int i = 0; i < 16; ++i) {
        if (!std::isfinite(matrix.m[i])) {
            return false;
        }
    }
    return true;
}

}  // namespace

TEST(GltfSkinnedLoadValidationTest, FoxLoadsWithJointPaletteSample) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));
    ASSERT_TRUE(static_cast<bool>(asset.mesh));
    const std::uint32_t jointCount = asset.skeleton->GetJointCount();
    EXPECT_GT(jointCount, 0U);
    EXPECT_GT(asset.skeleton->GetClipCount(), 0U);
    EXPECT_TRUE(asset.skeleton->WasGltfInverseBindProvided());
    EXPECT_TRUE(asset.skeleton->HasValidInverseBindData());

    Afire::Array<Afire::Matrix4> palette;
    palette.Resize(jointCount);
    asset.skeleton->ComputePalette(0, 0.0F, palette.GetData(), jointCount);
    EXPECT_TRUE(MatrixHasFiniteEntries(palette[0]));
}

TEST(GltfSkinnedLoadValidationTest, ValidatorAcceptsFoxAsset) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.skeleton));
    ASSERT_TRUE(static_cast<bool>(asset.mesh));

    Afire::GltfSkinnedLoadValidator validator(false);
    validator.ValidateSkinnedLoad(*asset.skeleton, *asset.mesh, foxPath.CStr());
    EXPECT_TRUE(validator.GetWarnings().IsEmpty());
}
