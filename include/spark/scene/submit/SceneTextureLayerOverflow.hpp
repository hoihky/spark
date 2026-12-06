#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"

#include <cstdint>

namespace Spark {

struct SceneRenderParams;

/** Which material map failed to resolve into the scene texture array. */
enum class SceneTextureMapKind : std::uint8_t {
    Unknown = 0,
    Albedo,
    Normal,
    MetallicRoughness,
    Emissive,
    IridescenceThickness,
    Other,
};

/** Per-frame accumulator; cleared at the start of lit scene submit. */
struct SceneTextureLayerOverflowFrame {
    static constexpr std::uint32_t kMaxRecordedDrops = 6U;

    struct Drop {
        Utf8String materialPath{};
        Utf8String textureName{};
        SceneTextureMapKind mapKind = SceneTextureMapKind::Unknown;
        bool isHdr = false;
    };

    std::uint32_t dropCount = 0U;
    std::uint32_t litDrawCountAtFirstDrop = 0U;
    std::uint32_t ldrLayersUsedAtFirstDrop = 0U;
    std::uint32_t hdrLayersUsedAtFirstDrop = 0U;
    Array<Drop> recentDrops{};

    [[nodiscard]] bool AnyDrops() const noexcept { return dropCount > 0U; }
};

namespace SceneTextureLayerOverflow {

void ResetFrame(SceneRenderParams& params) noexcept;

void RecordDrop(
        SceneRenderParams& params,
        bool isHdr,
        const char* textureName,
        SceneTextureMapKind mapKind = SceneTextureMapKind::Unknown) noexcept;

/** One-frame stderr summary + <c>screenOverlayTexts</c> when <c>dropCount &gt; 0</c>. */
void EmitDebugUx(SceneRenderParams& params) noexcept;

[[nodiscard]] const char* MapKindLabel(SceneTextureMapKind kind) noexcept;

}  // namespace SceneTextureLayerOverflow

}  // namespace Spark