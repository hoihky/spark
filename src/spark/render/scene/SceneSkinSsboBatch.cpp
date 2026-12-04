#include "spark/render/scene/SceneSkinSsboBatch.hpp"

#include "spark/core/SharedPtr.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/scene/submit/SceneSkinnedDrawPalette.hpp"

#include <cstring>

namespace Spark {

namespace {

[[nodiscard]] const Array<Matrix4>* ResolvePaletteForDraw(
        const SceneDrawItem& draw,
        const SceneRenderParams* scene,
        const Array<SceneDrawItem>& sceneDraws) noexcept {
    if (scene != nullptr && draw.skinnedPaletteHandle != SceneRenderParams::kInvalidSkinnedPaletteHandle &&
        draw.skinnedPaletteHandle < scene->skinnedSubmitPalettes.GetSize()) {
        const SharedPtr<Array<Matrix4>>& stored = scene->skinnedSubmitPalettes[draw.skinnedPaletteHandle];
        if (stored && !stored->IsEmpty()) {
            return stored.Get();
        }
    }
    return SceneSkinnedDrawPalette::ResolveForDraw(draw, scene, sceneDraws);
}

}  // namespace

void BatchUploadSkinnedPalettes(
        const SceneRenderParams* scene,
        const std::uint32_t frameIndex,
        Array<void*>* skinSsboMapped,
        const std::uint32_t maxSkinJoints,
        SceneSkinSsboFrameState& state) noexcept {
    state.paletteBaseByHandle.Clear();
    state.uploaded = false;
    if (scene == nullptr || skinSsboMapped == nullptr || frameIndex >= skinSsboMapped->GetSize() ||
        (*skinSsboMapped)[frameIndex] == nullptr || maxSkinJoints == 0U || scene->skinnedSubmitPalettes.IsEmpty()) {
        return;
    }
    void* const ssbo = (*skinSsboMapped)[frameIndex];
    auto* jointOut = static_cast<Matrix4*>(ssbo);
    std::uint32_t writeJoint = 0U;
    state.paletteBaseByHandle.Resize(scene->skinnedSubmitPalettes.GetSize());
    for (std::uint32_t hi = 0; hi < static_cast<std::uint32_t>(scene->skinnedSubmitPalettes.GetSize()); ++hi) {
        state.paletteBaseByHandle[hi] = writeJoint;
        const SharedPtr<Array<Matrix4>>& palette = scene->skinnedSubmitPalettes[hi];
        if (!palette || palette->IsEmpty()) {
            continue;
        }
        const std::uint32_t jc = static_cast<std::uint32_t>(palette->GetSize());
        if (jc == 0U || jc > maxSkinJoints) {
            continue;
        }
        if (writeJoint + jc > maxSkinJoints) {
            break;
        }
        std::memcpy(jointOut + writeJoint, palette->GetData(), static_cast<std::size_t>(jc) * sizeof(Matrix4));
        writeJoint += jc;
    }
    state.uploaded = writeJoint > 0U;
}

void ApplySkinnedPalettePush(
        const SceneDrawItem& draw,
        const SceneRenderParams* scene,
        const Array<SceneDrawItem>& sceneDraws,
        const SceneSkinSsboFrameState* batchState,
        const std::uint32_t maxSkinJoints,
        std::int32_t& outUseSkinning,
        std::int32_t& outJointCount,
        std::int32_t& outSkinPaletteBase) noexcept {
    outUseSkinning = 0;
    outJointCount = 0;
    outSkinPaletteBase = 0;
    if (!draw.skinnedMesh) {
        return;
    }

    if (batchState != nullptr && batchState->uploaded && scene != nullptr &&
        draw.skinnedPaletteHandle != SceneRenderParams::kInvalidSkinnedPaletteHandle &&
        draw.skinnedPaletteHandle < batchState->paletteBaseByHandle.GetSize() &&
        draw.skinnedPaletteHandle < scene->skinnedSubmitPalettes.GetSize()) {
        const SharedPtr<Array<Matrix4>>& stored = scene->skinnedSubmitPalettes[draw.skinnedPaletteHandle];
        if (stored && !stored->IsEmpty()) {
            const std::uint32_t jc = static_cast<std::uint32_t>(stored->GetSize());
            if (jc > 0U && jc <= maxSkinJoints) {
                outUseSkinning = 1;
                outJointCount = static_cast<std::int32_t>(jc);
                outSkinPaletteBase = static_cast<std::int32_t>(batchState->paletteBaseByHandle[draw.skinnedPaletteHandle]);
                return;
            }
        }
    }

    const Array<Matrix4>* palette = nullptr;
    if (!draw.jointPalette.IsEmpty()) {
        palette = &draw.jointPalette;
    } else {
        palette = ResolvePaletteForDraw(draw, scene, sceneDraws);
    }
    if (palette == nullptr || palette->IsEmpty()) {
        return;
    }
    const std::uint32_t jc = static_cast<std::uint32_t>(palette->GetSize());
    if (jc == 0U || jc > maxSkinJoints) {
        return;
    }
    outUseSkinning = 1;
    outJointCount = static_cast<std::int32_t>(jc);
    outSkinPaletteBase = 0;
}

}  // namespace Spark