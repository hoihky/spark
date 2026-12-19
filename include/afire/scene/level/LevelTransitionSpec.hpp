#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"

namespace Afire {

struct LitSceneSubmitOptions;

/** Presentation + load parameters for a single map (non-additive swap). */
class LevelTransitionSpec final {
public:
    [[nodiscard]] static LevelTransitionSpec OutdoorCampaignDefault(const char* scenePath) noexcept;
    [[nodiscard]] static LevelTransitionSpec FromSceneAssetPath(const Utf8String& scenePath) noexcept;

    void ApplyToLitSubmit(LitSceneSubmitOptions& options) const noexcept;

    Utf8String scenePath{};
    Utf8String spawnPointName{"Player"};
    SceneLightingProfile lightingProfile = SceneLightingProfile::Default;
    bool enableIbl = true;
    float exposureOverride = 0.0F;
};

}  // namespace Afire