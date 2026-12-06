#pragma once

#include "spark/render/shadow/VulkanShadowCastDraw.hpp"

#include <cstddef>
#include <cstdint>

namespace Spark::SceneShadowPushConstantsLayout {

using Push = VulkanShadowPushConstants;

inline constexpr std::size_t kPaddedSize = sizeof(Push);

struct MemberOffset {
    const char* glslName;
    std::size_t cppOffset;
};

/** Matches <c>ShadowPush</c> in <c>shadow_depth.vert</c> (skinned shadow cast). */
inline constexpr MemberOffset kSkinnedMemberOffsets[] = {
        {"model", offsetof(Push, model)},
        {"lightViewProj", offsetof(Push, lightViewProj)},
        {"useSkinning", offsetof(Push, useSkinning)},
        {"jointCount", offsetof(Push, jointCount)},
        {"skinPaletteBase", offsetof(Push, skinPaletteBase)},
        {"_sp1", offsetof(Push, sp1)},
};

inline constexpr std::size_t kSkinnedMemberOffsetCount =
        sizeof(kSkinnedMemberOffsets) / sizeof(kSkinnedMemberOffsets[0]);

/**
 * Instanced shadow shader reuses the fourth int slot as <c>instanceBase</c> (same offset as
 * <c>skinPaletteBase</c> in C++).
 */
inline constexpr MemberOffset kInstancedMemberOffsets[] = {
        {"model", offsetof(Push, model)},
        {"lightViewProj", offsetof(Push, lightViewProj)},
        {"useSkinning", offsetof(Push, useSkinning)},
        {"jointCount", offsetof(Push, jointCount)},
        {"instanceBase", offsetof(Push, skinPaletteBase)},
        {"_sp1", offsetof(Push, sp1)},
};

inline constexpr std::size_t kInstancedMemberOffsetCount =
        sizeof(kInstancedMemberOffsets) / sizeof(kInstancedMemberOffsets[0]);

static_assert(kPaddedSize == 144U);
static_assert(offsetof(Push, useSkinning) == 128U);
static_assert(offsetof(Push, jointCount) == 132U);
static_assert(offsetof(Push, skinPaletteBase) == 136U);
static_assert(offsetof(Push, sp1) == 140U);

}  // namespace Spark::SceneShadowPushConstantsLayout