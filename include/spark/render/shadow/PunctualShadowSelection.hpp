#pragma once

#include "spark/engine/SceneRenderParams.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/render/shadow/VulkanPunctualShadowGpu.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Spark {

/** Distance × luminance heuristic when {@link ScenePointLight::shadowPriority} ties. */
inline float PunctualShadowHeuristicScore(
        const Vector3& cameraPositionWorld,
        const Vector3& lightPositionWorld,
        const float intensity,
        const Vector3& color) {
    const Vector3 delta = lightPositionWorld - cameraPositionWorld;
    const float dist = delta.Length();
    const float lum = color.x * 0.2126F + color.y * 0.7152F + color.z * 0.0722F;
    return intensity * lum / (1.0F + dist * 0.08F);
}

struct PunctualShadowSelectionCandidate {
    std::size_t lightIndex = 0;
    std::int32_t shadowPriority = 0;
    float heuristicScore = 0.0F;
};

inline bool PunctualShadowSelectionCandidateHigherRank(
        const PunctualShadowSelectionCandidate& a,
        const PunctualShadowSelectionCandidate& b) noexcept {
    if (a.shadowPriority != b.shadowPriority) {
        return a.shadowPriority > b.shadowPriority;
    }
    return a.heuristicScore > b.heuristicScore;
}

/** Indices into <c>scene.pointLights</c> that receive shadow map slots this frame (highest priority first). */
inline std::vector<std::size_t> SelectPointShadowLightIndices(
        const SceneRenderParams& scene,
        const std::uint32_t maxShadowMaps = kMaxPointShadowMaps) {
    std::vector<PunctualShadowSelectionCandidate> candidates;
    candidates.reserve(scene.pointLights.GetSize());
    for (std::size_t i = 0; i < scene.pointLights.GetSize(); ++i) {
        const ScenePointLight& light = scene.pointLights[i];
        if (!light.castsShadow) {
            continue;
        }
        PunctualShadowSelectionCandidate c{};
        c.lightIndex = i;
        c.shadowPriority = light.shadowPriority;
        c.heuristicScore =
                PunctualShadowHeuristicScore(scene.cameraPositionWorld, light.positionWorld, light.intensity, light.color);
        candidates.push_back(c);
    }
    std::sort(
            candidates.begin(),
            candidates.end(),
            [](const PunctualShadowSelectionCandidate& a, const PunctualShadowSelectionCandidate& b) {
                return PunctualShadowSelectionCandidateHigherRank(a, b);
            });
    const std::size_t keep = std::min(candidates.size(), static_cast<std::size_t>(maxShadowMaps));
    std::vector<std::size_t> indices;
    indices.reserve(keep);
    for (std::size_t slot = 0; slot < keep; ++slot) {
        indices.push_back(candidates[slot].lightIndex);
    }
    return indices;
}

/** Indices into <c>scene.spotLights</c> that receive shadow atlas tiles this frame. */
inline std::vector<std::size_t> SelectSpotShadowLightIndices(
        const SceneRenderParams& scene,
        const std::uint32_t maxShadowMaps = kMaxSpotShadowMaps) {
    std::vector<PunctualShadowSelectionCandidate> candidates;
    candidates.reserve(scene.spotLights.GetSize());
    for (std::size_t i = 0; i < scene.spotLights.GetSize(); ++i) {
        const SceneSpotLight& light = scene.spotLights[i];
        if (!light.castsShadow) {
            continue;
        }
        PunctualShadowSelectionCandidate c{};
        c.lightIndex = i;
        c.shadowPriority = light.shadowPriority;
        c.heuristicScore =
                PunctualShadowHeuristicScore(scene.cameraPositionWorld, light.positionWorld, light.intensity, light.color);
        candidates.push_back(c);
    }
    std::sort(
            candidates.begin(),
            candidates.end(),
            [](const PunctualShadowSelectionCandidate& a, const PunctualShadowSelectionCandidate& b) {
                return PunctualShadowSelectionCandidateHigherRank(a, b);
            });
    const std::size_t keep = std::min(candidates.size(), static_cast<std::size_t>(maxShadowMaps));
    std::vector<std::size_t> indices;
    indices.reserve(keep);
    for (std::size_t slot = 0; slot < keep; ++slot) {
        indices.push_back(candidates[slot].lightIndex);
    }
    return indices;
}

}  // namespace Spark