#include "spark/scene/submit/SceneTextureLayerOverflow.hpp"

#include "spark/core/Utility.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/scene/SceneTextureLayerBudget.hpp"

#include <cstdio>

namespace Spark {

namespace SceneTextureLayerOverflow {

namespace {

[[nodiscard]] std::uint32_t CountLitMeshDraws(const SceneRenderParams& params) noexcept {
    return static_cast<std::uint32_t>(params.draws.GetSize() + params.transparentDraws.GetSize());
}

void PushOverlayLine(SceneRenderParams& params, const char* line, const float y, const Vector3& color) {
    if (line == nullptr || line[0] == '\0') {
        return;
    }
    ScreenTextDraw draw{};
    draw.text = Utf8String(line);
    draw.x = 12.0F;
    draw.y = y;
    draw.sizePixels = 15.0F;
    draw.color = color;
    draw.alpha = 0.95F;
    draw.bold = true;
    draw.paintOrder = params.NextUiPaintOrder();
    params.screenOverlayTexts.PushBack(MoveTemp(draw));
}

}  // namespace

const char* MapKindLabel(const SceneTextureMapKind kind) noexcept {
    switch (kind) {
        case SceneTextureMapKind::Albedo:
            return "albedo";
        case SceneTextureMapKind::Normal:
            return "normal";
        case SceneTextureMapKind::MetallicRoughness:
            return "metallicRoughness";
        case SceneTextureMapKind::Emissive:
            return "emissive";
        case SceneTextureMapKind::IridescenceThickness:
            return "iridescenceThickness";
        case SceneTextureMapKind::Other:
            return "map";
        default:
            return "texture";
    }
}

void ResetFrame(SceneRenderParams& params) noexcept {
    params.textureLayerOverflow = SceneTextureLayerOverflowFrame{};
    params.textureLayerResolveMaterialPath.Clear();
    params.textureLayerResolveMapKind = SceneTextureMapKind::Unknown;
}

void RecordDrop(
        SceneRenderParams& params,
        const bool isHdr,
        const char* textureName,
        const SceneTextureMapKind mapKind) noexcept {
    SceneTextureLayerOverflowFrame& frame = params.textureLayerOverflow;
    if (frame.dropCount == 0U) {
        frame.litDrawCountAtFirstDrop = CountLitMeshDraws(params);
        frame.ldrLayersUsedAtFirstDrop = static_cast<std::uint32_t>(params.sceneTextures.GetSize());
        frame.hdrLayersUsedAtFirstDrop = static_cast<std::uint32_t>(params.sceneHdrTextures.GetSize());
    }
    ++frame.dropCount;

    if (frame.recentDrops.GetSize() < SceneTextureLayerOverflowFrame::kMaxRecordedDrops) {
        SceneTextureLayerOverflowFrame::Drop drop{};
        drop.materialPath = params.textureLayerResolveMaterialPath;
        if (textureName != nullptr) {
            drop.textureName = Utf8String(textureName);
        }
        drop.mapKind = mapKind != SceneTextureMapKind::Unknown ? mapKind : params.textureLayerResolveMapKind;
        drop.isHdr = isHdr;
        frame.recentDrops.PushBack(MoveTemp(drop));
    }
}

void EmitDebugUx(SceneRenderParams& params) noexcept {
    const SceneTextureLayerOverflowFrame& frame = params.textureLayerOverflow;
    if (!frame.AnyDrops()) {
        return;
    }

    const std::uint32_t ldrCap = SceneTextureLayerBudget::kMaxLdrLayers;
    const std::uint32_t hdrCap = SceneTextureLayerBudget::kMaxHdrLayers;
    const std::uint32_t litDrawsEnd = CountLitMeshDraws(params);
    const std::uint32_t ldrUsed = static_cast<std::uint32_t>(params.sceneTextures.GetSize());
    const std::uint32_t hdrUsed = static_cast<std::uint32_t>(params.sceneHdrTextures.GetSize());

    const SceneTextureLayerOverflowFrame::Drop* last = nullptr;
    if (!frame.recentDrops.IsEmpty()) {
        last = &frame.recentDrops[frame.recentDrops.GetSize() - 1U];
    }

    if (last != nullptr) {
        std::fprintf(
                stderr,
                "Spark: scene texture layer overflow — drops=%u litDraws=%u (first@%u) LDR=%u/%u HDR=%u/%u "
                "lastMaterial=\"%s\" lastTexture=\"%s\" (%s%s)\n",
                frame.dropCount,
                litDrawsEnd,
                frame.litDrawCountAtFirstDrop,
                ldrUsed,
                ldrCap,
                hdrUsed,
                hdrCap,
                last->materialPath.IsEmpty() ? "(none)" : last->materialPath.CStr(),
                last->textureName.IsEmpty() ? "(unnamed)" : last->textureName.CStr(),
                last->isHdr ? "HDR " : "LDR ",
                MapKindLabel(last->mapKind));
    } else {
        std::fprintf(
                stderr,
                "Spark: scene texture layer overflow — drops=%u litDraws=%u LDR=%u/%u HDR=%u/%u\n",
                frame.dropCount,
                litDrawsEnd,
                ldrUsed,
                ldrCap,
                hdrUsed,
                hdrCap);
    }

    const Vector3 warnColor{1.0F, 0.38F, 0.32F};
    char line0[192];
    std::snprintf(
            line0,
            sizeof(line0),
            "TEXTURE LAYER OVERFLOW — LDR %u/%u  HDR %u/%u  dropped %u",
            ldrUsed,
            ldrCap,
            hdrUsed,
            hdrCap,
            frame.dropCount);
    PushOverlayLine(params, line0, 28.0F, warnColor);

    char line1[192];
    std::snprintf(
            line1,
            sizeof(line1),
            "lit mesh draws: %u (first drop @ %u)",
            litDrawsEnd,
            frame.litDrawCountAtFirstDrop);
    PushOverlayLine(params, line1, 48.0F, warnColor);

    if (last != nullptr) {
        char line2[256];
        const char* mat = last->materialPath.IsEmpty() ? "(no material key)" : last->materialPath.CStr();
        const char* tex = last->textureName.IsEmpty() ? "(unnamed texture)" : last->textureName.CStr();
        std::snprintf(
                line2,
                sizeof(line2),
                "last: %s  |  %s (%s%s)",
                mat,
                tex,
                last->isHdr ? "HDR " : "",
                MapKindLabel(last->mapKind));
        PushOverlayLine(params, line2, 68.0F, warnColor);
    }

    PushOverlayLine(params, "Pack atlases or reduce unique materials (see 3D_ACTION_GAME_GAPS.md §2)", 88.0F, warnColor);
}

}  // namespace SceneTextureLayerOverflow

}  // namespace Spark