#pragma once

#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"

namespace Spark {

class Scene;

/**
 * Bundles the per-frame lighting / particle / sort inputs for lit scene submit.
 * Defaults match <c>SceneRenderParams</c> and typical 3D demos.
 *
 * Prefer this over long positional argument lists; existing overloads remain valid.
 */
struct LitSceneSubmitOptions {
    Vector3 lightDirectionWorld{0.35F, 0.92F, 0.18F};
    Vector3 lightColor{1.0F, 0.97F, 0.9F};
    float lightIntensity = 0.92F;
    Vector3 ambientColor{0.05F, 0.055F, 0.07F};
    bool enableParticles = false;
    Vector3 particleCameraRight{1.0F, 0.0F, 0.0F};
    Vector3 particleCameraUp{0.0F, 1.0F, 0.0F};
    float sceneTimeSeconds = 0.0F;
    SceneSpriteSortMode spriteSortMode = SceneSpriteSortMode::SortOrderOnly;
    const Scene* sceneForCulling = nullptr;
    /** Limits draws/lights to this loaded map instance (persistent player uses invalid id). */
    SceneInstanceId activeSceneInstanceId = kInvalidSceneInstanceId;
    bool includePersistentObjects = true;
    SceneLightingProfile lightingProfile = SceneLightingProfile::Default;
    bool enableIbl = true;
    /** When &gt; 0, overrides tonemap exposure on <c>SceneRenderParams</c>. */
    float exposureOverride = 0.0F;

    LitSceneSubmitOptions& WithDirectionalLight(
            const Vector3& directionWorld,
            const Vector3& color,
            const float intensity) noexcept {
        lightDirectionWorld = directionWorld;
        lightColor = color;
        lightIntensity = intensity;
        return *this;
    }

    LitSceneSubmitOptions& WithAmbient(const Vector3& color) noexcept {
        ambientColor = color;
        return *this;
    }

    LitSceneSubmitOptions& WithParticles(
            const bool enabled,
            const Vector3& cameraRight,
            const Vector3& cameraUp) noexcept {
        enableParticles = enabled;
        particleCameraRight = cameraRight;
        particleCameraUp = cameraUp;
        return *this;
    }

    LitSceneSubmitOptions& WithSceneTime(const float seconds) noexcept {
        sceneTimeSeconds = seconds;
        return *this;
    }

    LitSceneSubmitOptions& WithSpriteSortMode(const SceneSpriteSortMode mode) noexcept {
        spriteSortMode = mode;
        return *this;
    }

    LitSceneSubmitOptions& WithSceneForCulling(const Scene* scene) noexcept {
        sceneForCulling = scene;
        return *this;
    }

    LitSceneSubmitOptions& WithActiveSceneInstance(
            const SceneInstanceId instanceId,
            const bool persistentObjects = true) noexcept {
        activeSceneInstanceId = instanceId;
        includePersistentObjects = persistentObjects;
        return *this;
    }

    LitSceneSubmitOptions& WithLightingProfile(const SceneLightingProfile profile) noexcept {
        lightingProfile = profile;
        return *this;
    }

    LitSceneSubmitOptions& WithIbl(const bool enabled) noexcept {
        enableIbl = enabled;
        return *this;
    }

    LitSceneSubmitOptions& WithExposureOverride(const float exposure) noexcept {
        exposureOverride = exposure;
        return *this;
    }
};

}  // namespace Spark
