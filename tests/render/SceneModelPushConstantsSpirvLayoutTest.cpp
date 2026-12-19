#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/render/scene/SceneModelPushConstantsLayout.hpp"
#include "tests/render/SpirvPushLayoutTestUtil.hpp"

namespace {

#if defined(AFIRE_HAS_SPIRV_REFLECT) && AFIRE_HAS_SPIRV_REFLECT

void ExpectScenePushMatchesCpp(const char* spirvPath) {
    using Push = Afire::SceneModelPushConstantsLayout::Push;
    Afire::SpirvPushLayoutTestUtil::ExpectPushMatchesCppLayout(
            spirvPath,
            sizeof(Push),
            Afire::SceneModelPushConstantsLayout::kPaddedSize,
            reinterpret_cast<const Afire::SpirvPushLayoutTestUtil::MemberOffset*>(
                    Afire::SceneModelPushConstantsLayout::kMemberOffsets),
            Afire::SceneModelPushConstantsLayout::kMemberOffsetCount);
}

#endif

}  // namespace

TEST(SceneModelPushConstantsLayoutTest, CppStructSizeIs424Bytes) {
    EXPECT_EQ(424U, sizeof(Afire::SceneModelPushConstantsLayout::Push));
    EXPECT_EQ(424U, Afire::SceneModelPushConstantsLayout::kPaddedSize);
}

#if defined(AFIRE_HAS_SPIRV_REFLECT) && AFIRE_HAS_SPIRV_REFLECT

TEST(SceneModelPushConstantsLayoutTest, MatchesSceneVertSpirv) {
    ExpectScenePushMatchesCpp(
            Afire::SpirvPushLayoutTestUtil::JoinShaderSpvPath(AFIRE_SHADER_SPV_DIR, "scene.vert.spv").c_str());
}

TEST(SceneModelPushConstantsLayoutTest, MatchesSceneFragSpirv) {
    ExpectScenePushMatchesCpp(
            Afire::SpirvPushLayoutTestUtil::JoinShaderSpvPath(AFIRE_SHADER_SPV_DIR, "scene.frag.spv").c_str());
}

#else

TEST(SceneModelPushConstantsLayoutTest, MatchesCompiledSceneShaders) {
    GTEST_SKIP() << "SPIRV-Reflect not available (set VULKAN_SDK with source/SPIRV-Reflect)";
}

#endif