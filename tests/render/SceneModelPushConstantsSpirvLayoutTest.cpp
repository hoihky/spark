#include <gtest/gtest.h>

#include "spark/config.hpp"
#include "spark/render/scene/SceneModelPushConstantsLayout.hpp"
#include "tests/render/SpirvPushLayoutTestUtil.hpp"

namespace {

#if defined(SPARK_HAS_SPIRV_REFLECT) && SPARK_HAS_SPIRV_REFLECT

void ExpectScenePushMatchesCpp(const char* spirvPath) {
    using Push = Spark::SceneModelPushConstantsLayout::Push;
    Spark::SpirvPushLayoutTestUtil::ExpectPushMatchesCppLayout(
            spirvPath,
            sizeof(Push),
            Spark::SceneModelPushConstantsLayout::kPaddedSize,
            reinterpret_cast<const Spark::SpirvPushLayoutTestUtil::MemberOffset*>(
                    Spark::SceneModelPushConstantsLayout::kMemberOffsets),
            Spark::SceneModelPushConstantsLayout::kMemberOffsetCount);
}

#endif

}  // namespace

TEST(SceneModelPushConstantsLayoutTest, CppStructSizeIs352Bytes) {
    EXPECT_EQ(352U, sizeof(Spark::SceneModelPushConstantsLayout::Push));
    EXPECT_EQ(352U, Spark::SceneModelPushConstantsLayout::kPaddedSize);
}

#if defined(SPARK_HAS_SPIRV_REFLECT) && SPARK_HAS_SPIRV_REFLECT

TEST(SceneModelPushConstantsLayoutTest, MatchesSceneVertSpirv) {
    ExpectScenePushMatchesCpp(
            Spark::SpirvPushLayoutTestUtil::JoinShaderSpvPath(SPARK_SHADER_SPV_DIR, "scene.vert.spv").c_str());
}

TEST(SceneModelPushConstantsLayoutTest, MatchesSceneFragSpirv) {
    ExpectScenePushMatchesCpp(
            Spark::SpirvPushLayoutTestUtil::JoinShaderSpvPath(SPARK_SHADER_SPV_DIR, "scene.frag.spv").c_str());
}

#else

TEST(SceneModelPushConstantsLayoutTest, MatchesCompiledSceneShaders) {
    GTEST_SKIP() << "SPIRV-Reflect not available (set VULKAN_SDK with source/SPIRV-Reflect)";
}

#endif