#include <gtest/gtest.h>

#include "spark/config.hpp"
#include "spark/render/scene/SceneShadowPushConstantsLayout.hpp"
#include "tests/render/SpirvPushLayoutTestUtil.hpp"

namespace {

#if defined(SPARK_HAS_SPIRV_REFLECT) && SPARK_HAS_SPIRV_REFLECT

void ExpectShadowPushMatchesCpp(
        const char* spirvPath,
        const Spark::SceneShadowPushConstantsLayout::MemberOffset* members,
        const std::size_t memberCount) {
    using Push = Spark::SceneShadowPushConstantsLayout::Push;
    Spark::SpirvPushLayoutTestUtil::ExpectPushMatchesCppLayout(
            spirvPath,
            sizeof(Push),
            Spark::SceneShadowPushConstantsLayout::kPaddedSize,
            reinterpret_cast<const Spark::SpirvPushLayoutTestUtil::MemberOffset*>(members),
            memberCount);
}

#endif

}  // namespace

TEST(SceneShadowPushConstantsLayoutTest, CppStructSizeIs144Bytes) {
    EXPECT_EQ(144U, sizeof(Spark::SceneShadowPushConstantsLayout::Push));
    EXPECT_EQ(144U, Spark::SceneShadowPushConstantsLayout::kPaddedSize);
    EXPECT_EQ(Spark::SceneShadowPushConstantsLayout::kSkinnedMemberOffsets[4].cppOffset,
              Spark::SceneShadowPushConstantsLayout::kInstancedMemberOffsets[4].cppOffset);
}

#if defined(SPARK_HAS_SPIRV_REFLECT) && SPARK_HAS_SPIRV_REFLECT

TEST(SceneShadowPushConstantsLayoutTest, MatchesShadowDepthVertSpirv) {
    ExpectShadowPushMatchesCpp(
            Spark::SpirvPushLayoutTestUtil::JoinShaderSpvPath(SPARK_SHADER_SPV_DIR, "shadow_depth.vert.spv")
                    .c_str(),
            Spark::SceneShadowPushConstantsLayout::kSkinnedMemberOffsets,
            Spark::SceneShadowPushConstantsLayout::kSkinnedMemberOffsetCount);
}

TEST(SceneShadowPushConstantsLayoutTest, MatchesShadowDepthInstancedVertSpirv) {
    ExpectShadowPushMatchesCpp(
            Spark::SpirvPushLayoutTestUtil::JoinShaderSpvPath(
                    SPARK_SHADER_SPV_DIR, "shadow_depth_instanced.vert.spv")
                    .c_str(),
            Spark::SceneShadowPushConstantsLayout::kInstancedMemberOffsets,
            Spark::SceneShadowPushConstantsLayout::kInstancedMemberOffsetCount);
}

#else

TEST(SceneShadowPushConstantsLayoutTest, MatchesCompiledShadowShaders) {
    GTEST_SKIP() << "SPIRV-Reflect not available (set VULKAN_SDK with source/SPIRV-Reflect)";
}

#endif