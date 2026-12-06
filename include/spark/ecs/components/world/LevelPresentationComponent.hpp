#pragma once

#include "spark/ecs/GameComponent.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"

namespace Spark {

/** Per-map lighting / IBL / exposure applied when the level instance becomes active. */
class LevelPresentationComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::LevelPresentation;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void SetLightingProfile(const SceneLightingProfile profile) noexcept { lightingProfile = profile; }
    [[nodiscard]] SceneLightingProfile GetLightingProfile() const noexcept { return lightingProfile; }

    void SetEnableIbl(const bool value) noexcept { enableIbl = value; }
    [[nodiscard]] bool GetEnableIbl() const noexcept { return enableIbl; }

    /** 0 = leave exposure unchanged from path heuristics. */
    void SetExposureOverride(const float exposure) noexcept { exposureOverride = exposure; }
    [[nodiscard]] float GetExposureOverride() const noexcept { return exposureOverride; }

private:
    SceneLightingProfile lightingProfile = SceneLightingProfile::Default;
    bool enableIbl = true;
    float exposureOverride = 0.0F;
};

}  // namespace Spark