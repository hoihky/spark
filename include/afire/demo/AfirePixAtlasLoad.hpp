#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "afire/scene/texture/Texture2D.hpp"

#include <cstdint>

namespace Afire {

struct AfirePixAtlasClip {
    Utf8String name{};
    std::uint32_t firstFrame = 0;
    std::uint32_t frameCount = 1;
    float framesPerSecond = 8.0F;
    bool loop = true;
};

/** Parsed <c>*.afire-atlas.json</c> (format <c>afire-sprite-atlas-v1</c>). */
struct AfirePixAtlasManifest {
    Utf8String textureFileName{};
    std::uint32_t columns = 1;
    std::uint32_t rows = 1;
    std::uint32_t frameWidth = 0;
    std::uint32_t frameHeight = 0;
    std::uint32_t padding = 0;
    bool nearestFilter = true;
    Array<AfirePixAtlasClip> clips{};
};

/**
 * Loads manifest JSON from Afire asset roots (see <c>AFIRE_ASSETS_DIR</c>, <c>assets/</c>, …).
 * @p manifestRelativePath e.g. <c>/sprites/afire_pix/slime.afire-atlas.json</c>.
 * @p outResolvedManifestPath receives the filesystem path that was read (for texture sibling lookup).
 */
[[nodiscard]] bool TryLoadAfirePixAtlasManifest(
        const char* manifestRelativePath,
        AfirePixAtlasManifest& out,
        Utf8String& outResolvedManifestPath) noexcept;

/** Loads the PNG named in the manifest next to the resolved manifest file. */
[[nodiscard]] bool TryLoadAfirePixAtlasTexture(
        const AfirePixAtlasManifest& manifest,
        const Utf8String& resolvedManifestPath,
        Texture2D& out) noexcept;

/** Configures grid + clips on an existing animator component. */
void ApplyAfirePixManifestToAnimator(
        const AfirePixAtlasManifest& manifest,
        SpriteAnimatorComponent& animator) noexcept;

}  // namespace Afire
