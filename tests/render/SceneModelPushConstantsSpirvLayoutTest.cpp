#include <gtest/gtest.h>

#include "spark/config.hpp"
#include "spark/render/scene/SceneModelPushConstantsLayout.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#if defined(SPARK_HAS_SPIRV_REFLECT) && SPARK_HAS_SPIRV_REFLECT
#include "spirv_reflect.h"
#endif

namespace {

#if defined(SPARK_HAS_SPIRV_REFLECT) && SPARK_HAS_SPIRV_REFLECT

[[nodiscard]] std::vector<std::uint8_t> ReadBinaryFile(const char* path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        return {};
    }
    const std::streamsize size = in.tellg();
    if (size <= 0) {
        return {};
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    in.seekg(0, std::ios::beg);
    if (!in.read(reinterpret_cast<char*>(bytes.data()), size)) {
        return {};
    }
    return bytes;
}

[[nodiscard]] const SpvReflectBlockVariable* FindPushConstantBlock(const SpvReflectShaderModule& module) {
    for (std::uint32_t bi = 0; bi < module.push_constant_block_count; ++bi) {
        const SpvReflectBlockVariable& block = module.push_constant_blocks[bi];
        if (block.name != nullptr &&
            (std::strcmp(block.name, "push") == 0 || std::strcmp(block.name, "Push") == 0)) {
            return &block;
        }
    }
    return nullptr;
}

[[nodiscard]] const SpvReflectBlockVariable* FindMemberByName(
        const SpvReflectBlockVariable& block,
        const char* memberName) {
    for (std::uint32_t mi = 0; mi < block.member_count; ++mi) {
        const SpvReflectBlockVariable& member = block.members[mi];
        if (member.name != nullptr && std::strcmp(member.name, memberName) == 0) {
            return &member;
        }
    }
    return nullptr;
}

void ExpectPushMatchesCppLayout(const char* spirvPath) {
    using Push = Spark::SceneModelPushConstantsLayout::Push;
    const std::vector<std::uint8_t> spirv = ReadBinaryFile(spirvPath);
    ASSERT_FALSE(spirv.empty()) << "Failed to read " << spirvPath;

    SpvReflectShaderModule module{};
    ASSERT_EQ(SPV_REFLECT_RESULT_SUCCESS, spvReflectCreateShaderModule(spirv.size(), spirv.data(), &module));

    const SpvReflectBlockVariable* pushBlock = FindPushConstantBlock(module);
    ASSERT_NE(pushBlock, nullptr) << spirvPath;
    EXPECT_EQ(static_cast<std::uint32_t>(sizeof(Push)), pushBlock->size)
            << "Push block size mismatch in " << spirvPath;
    EXPECT_EQ(static_cast<std::uint32_t>(Spark::SceneModelPushConstantsLayout::kPaddedSize), pushBlock->padded_size)
            << "Push block padded size mismatch in " << spirvPath;

    for (std::size_t i = 0; i < Spark::SceneModelPushConstantsLayout::kMemberOffsetCount; ++i) {
        const Spark::SceneModelPushConstantsLayout::MemberOffset& spec =
                Spark::SceneModelPushConstantsLayout::kMemberOffsets[i];
        const SpvReflectBlockVariable* member = FindMemberByName(*pushBlock, spec.glslName);
        ASSERT_NE(member, nullptr) << spirvPath << " missing member " << spec.glslName;
        EXPECT_EQ(spec.cppOffset, static_cast<std::size_t>(member->offset))
                << spirvPath << " offset for " << spec.glslName;
    }

    spvReflectDestroyShaderModule(&module);
}

[[nodiscard]] std::string JoinPath(const char* dir, const char* fileName) {
    std::string path(dir);
    if (!path.empty() && path.back() != '/') {
        path.push_back('/');
    }
    path.append(fileName);
    return path;
}

#endif  // SPARK_HAS_SPIRV_REFLECT

}  // namespace

TEST(SceneModelPushConstantsLayoutTest, CppStructSizeIs352Bytes) {
    EXPECT_EQ(352U, sizeof(Spark::SceneModelPushConstantsLayout::Push));
    EXPECT_EQ(352U, Spark::SceneModelPushConstantsLayout::kPaddedSize);
}

#if defined(SPARK_HAS_SPIRV_REFLECT) && SPARK_HAS_SPIRV_REFLECT

TEST(SceneModelPushConstantsLayoutTest, MatchesSceneVertSpirv) {
    ExpectPushMatchesCppLayout(JoinPath(SPARK_SHADER_SPV_DIR, "scene.vert.spv").c_str());
}

TEST(SceneModelPushConstantsLayoutTest, MatchesSceneFragSpirv) {
    ExpectPushMatchesCppLayout(JoinPath(SPARK_SHADER_SPV_DIR, "scene.frag.spv").c_str());
}

#else

TEST(SceneModelPushConstantsLayoutTest, MatchesCompiledSceneShaders) {
    GTEST_SKIP() << "SPIRV-Reflect not available (set VULKAN_SDK with source/SPIRV-Reflect)";
}

#endif