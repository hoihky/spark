#pragma once

#include "spark/core/Array.hpp"
#include "spark/engine/SceneRenderParams.hpp"

#include <cstdint>

namespace Spark {

/** Per-frame batched skin joint matrices in the skin SSBO (one base index per palette handle). */
struct SceneSkinSsboFrameState {
    Array<std::uint32_t> paletteBaseByHandle{};
    bool uploaded = false;
};

/** Upload all <c>skinnedSubmitPalettes</c> once into the frame SSBO; resets <c>state</c> each call. */
void BatchUploadSkinnedPalettes(
        const SceneRenderParams* scene,
        std::uint32_t frameIndex,
        Array<void*>* skinSsboMapped,
        std::uint32_t maxSkinJoints,
        SceneSkinSsboFrameState& state) noexcept;

/** Fills skinning push fields; uses batched SSBO offsets when <c>state.uploaded</c>. */
void ApplySkinnedPalettePush(
        const SceneDrawItem& draw,
        const SceneRenderParams* scene,
        const Array<SceneDrawItem>& sceneDraws,
        const SceneSkinSsboFrameState* batchState,
        std::uint32_t maxSkinJoints,
        std::int32_t& outUseSkinning,
        std::int32_t& outJointCount,
        std::int32_t& outSkinPaletteBase) noexcept;

}  // namespace Spark