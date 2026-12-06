#pragma once

#include "spark/engine/SceneRenderParams.hpp"

#include <cstdint>

namespace Spark::SceneTextureLayerBudget {

/** LDR scene texture array capacity (must match <c>VulkanSceneTextureUploader::kLayerCount</c>). */
inline constexpr std::uint32_t kMaxLdrLayers = SceneRenderParams::MaxSceneTextures;
/** HDR scene texture array capacity (must match <c>VulkanSceneHdrTextureUploader::kLayerCount</c>). */
inline constexpr std::uint32_t kMaxHdrLayers = SceneRenderParams::MaxSceneHdrTextures;

/** Largest layer index safe in <c>scene.frag</c> (<c>clamp(..., 0, 63)</c> for LDR). */
inline constexpr std::uint32_t kMaxLdrLayerIndex = kMaxLdrLayers - 1U;
/** Largest layer index safe in <c>scene.frag</c> (<c>clamp(..., 0, 7)</c> for HDR albedo). */
inline constexpr std::uint32_t kMaxHdrLayerIndex = kMaxHdrLayers - 1U;

static_assert(kMaxLdrLayers == 64U);
static_assert(kMaxHdrLayers == 8U);
static_assert(kMaxLdrLayerIndex == 63U);
static_assert(kMaxHdrLayerIndex == 7U);

}  // namespace Spark::SceneTextureLayerBudget