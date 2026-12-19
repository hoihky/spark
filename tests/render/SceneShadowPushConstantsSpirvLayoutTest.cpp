#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/render/scene/SceneShadowPushConstantsLayout.hpp"
#include "tests/render/SpirvPushLayoutTestUtil.hpp"

namespace {

#if defined(AFIRE_HAS_SPIRV_REFLECT) && AFIRE_HAS_SPIRV_REFLECT

void ExpectShadowPushMatchesCpp(
        const char* spirvPath,
        const Afire::SceneShadowPushConstantsLayout::MemberOffset* members,
        const std::size_t memberCount) {
    using Push = Afire::SceneShadowPushConstantsLayout::Push;
    Afire::SpirvPushLayoutTestUtil::ExpectPushMatchesCppLayout(
            spirvPath,
            sizeof(Push),
            Afire::SceneShadowPushConstantsLayout::kPaddedSize,
            reinterpret_cast<const Afire::SpirvPushLayoutTestUtil::MemberOffset*>(members),
            memberCount);
}

#endif

}  // namespace

TEST(SceneShadowPushConstantsLayoutTest, CppStructSizeIs144Bytes) {
    EXPECT_EQ(144U, sizeof(Afire::SceneShadowPushConstantsLayout::Push));
    EXPECT_EQ(144U, Afire::SceneShadowPushConstantsLayout::kPaddedSize);
    EXPECT_EQ(Afire::SceneShadowPushConstantsLayout::kSkinnedMemberOffsets[4].cppOffset,
              Afire::SceneShadowPushConstantsLayout::kInstancedMemberOffsets[4].cppOffset);
}

#if defined(AFIRE_HAS_SPIRV_REFLECT) && AFIRE_HAS_SPIRV_REFLECT

TEST(SceneShadowPushConstantsLayoutTest, MatchesShadowDepthVertSpirv) {
    ExpectShadowPushMatchesCpp(
            Afire::SpirvPushLayoutTestUtil::JoinShaderSpvPath(AFIRE_SHADER_SPV_DIR, "shadow_depth.vert.spv")
                    .c_str(),
            Afire::SceneShadowPushConstantsLayout::kSkinnedMemberOffsets,
            Afire::SceneShadowPushConstantsLayout::kSkinnedMemberOffsetCount);
}

TEST(SceneShadowPushConstantsLayoutTest, MatchesShadowDepthInstancedVertSpirv) {
    ExpectShadowPushMatchesCpp(
            Afire::SpirvPushLayoutTestUtil::JoinShaderSpvPath(
                    AFIRE_SHADER_SPV_DIR, "shadow_depth_instanced.vert.spv")
                    .c_str(),
            Afire::SceneShadowPushConstantsLayout::kInstancedMemberOffsets,
            Afire::SceneShadowPushConstantsLayout::kInstancedMemberOffsetCount);
}

#else

TEST(SceneShadowPushConstantsLayoutTest, MatchesCompiledShadowShaders) {
    GTEST_SKIP() << "SPIRV-Reflect not available (set VULKAN_SDK with source/SPIRV-Reflect)";
}

#endif