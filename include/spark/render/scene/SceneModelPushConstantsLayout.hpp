#pragma once

#include "spark/render/scene/VulkanSceneOpaquePass.hpp"

#include <cstddef>
#include <cstdint>

namespace Spark::SceneModelPushConstantsLayout {

using Push = VulkanSceneOpaquePass::ModelPushConstants;

inline constexpr std::size_t kPaddedSize = sizeof(Push);

/** GLSL <c>scene_push.glsl</c> member name and matching C++ <c>offsetof</c> (must match SPIR-V). */
struct MemberOffset {
    const char* glslName;
    std::size_t cppOffset;
};

inline constexpr MemberOffset kMemberOffsets[] = {
        {"model", offsetof(Push, model)},
        {"albedoTint", offsetof(Push, albedo)},
        {"textureLayer", offsetof(Push, textureLayer)},
        {"skyMode", offsetof(Push, skyMode)},
        {"metallic", offsetof(Push, metallic)},
        {"roughness", offsetof(Push, roughness)},
        {"emissive", offsetof(Push, emissive)},
        {"useSkinning", offsetof(Push, useSkinning)},
        {"jointCount", offsetof(Push, jointCount)},
        {"skinPaletteBase", offsetof(Push, skinPaletteBase)},
        {"shadingModel", offsetof(Push, shadingModel)},
        {"toonDiffuseBands", offsetof(Push, toonDiffuseBands)},
        {"toonRimIntensity", offsetof(Push, toonRimIntensity)},
        {"toonRimPower", offsetof(Push, toonRimPower)},
        {"normalMapLayer", offsetof(Push, normalMapLayer)},
        {"metallicRoughnessMapLayer", offsetof(Push, metallicRoughnessMapLayer)},
        {"emissiveMapLayer", offsetof(Push, emissiveMapLayer)},
        {"iridescenceThicknessMapLayer", offsetof(Push, iridescenceThicknessMapLayer)},
        {"metallicFactor", offsetof(Push, metallicFactor)},
        {"roughnessFactor", offsetof(Push, roughnessFactor)},
        {"occlusionStrength", offsetof(Push, occlusionStrength)},
        {"shadowFlags", offsetof(Push, shadowFlags)},
        {"alphaCutoff", offsetof(Push, alphaCutoff)},
        {"mapUvScale", offsetof(Push, mapUvScale)},
        {"mapUvOffset", offsetof(Push, mapUvOffset)},
        {"mapUvRotation", offsetof(Push, mapUvRotation)},
        {"mapTexCoordSet", offsetof(Push, mapTexCoordSet)},
        {"clearcoatFactor", offsetof(Push, clearcoatFactor)},
        {"clearcoatRoughnessFactor", offsetof(Push, clearcoatRoughnessFactor)},
        {"emissiveStrength", offsetof(Push, emissiveStrength)},
        {"transmissionFactor", offsetof(Push, transmissionFactor)},
        {"emissiveFactor", offsetof(Push, emissiveFactor)},
        {"albedoHdrLinear", offsetof(Push, albedoHdrLinear)},
        {"normalScale", offsetof(Push, normalScale)},
        {"iridescenceFactor", offsetof(Push, iridescenceFactor)},
        {"iridescenceIor", offsetof(Push, iridescenceIor)},
        {"iridescenceThicknessMin", offsetof(Push, iridescenceThicknessMin)},
        {"iridescenceThicknessMax", offsetof(Push, iridescenceThicknessMax)},
        {"sheenColorFactor", offsetof(Push, sheenColorFactor)},
        {"sheenRoughnessFactor", offsetof(Push, sheenRoughnessFactor)},
        {"sheenColorMapLayer", offsetof(Push, sheenColorMapLayer)},
        {"sheenRoughnessMapLayer", offsetof(Push, sheenRoughnessMapLayer)},
        {"instanceBase", offsetof(Push, instanceBase)},
};

inline constexpr std::size_t kMemberOffsetCount = sizeof(kMemberOffsets) / sizeof(kMemberOffsets[0]);

static_assert(kPaddedSize == 424U);
static_assert(offsetof(Push, textureLayer) == 80U);
static_assert(offsetof(Push, skinPaletteBase) == 120U);
static_assert(offsetof(Push, mapUvScale) == 176U);
static_assert(offsetof(Push, clearcoatFactor) == 344U);
static_assert(offsetof(Push, emissiveStrength) == 352U);
static_assert(offsetof(Push, transmissionFactor) == 356U);
static_assert(offsetof(Push, emissiveFactor) == 360U);
static_assert(offsetof(Push, albedoHdrLinear) == 372U);
static_assert(offsetof(Push, normalScale) == 376U);
static_assert(offsetof(Push, iridescenceFactor) == 380U);
static_assert(offsetof(Push, iridescenceThicknessMax) == 392U);
static_assert(offsetof(Push, sheenColorFactor) == 396U);
static_assert(offsetof(Push, sheenRoughnessMapLayer) == 416U);

}  // namespace Spark::SceneModelPushConstantsLayout