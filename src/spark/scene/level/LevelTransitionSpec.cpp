#include "spark/scene/level/LevelTransitionSpec.hpp"

#include "spark/scene/submit/LitSceneSubmitOptions.hpp"

#include <cstring>

namespace Spark {

namespace {

bool LooksIndoor(const Utf8String& path) noexcept {
    const char* c = path.CStr();
    return std::strstr(c, "indoor") != nullptr || std::strstr(c, "bunker") != nullptr;
}

}  // namespace

LevelTransitionSpec LevelTransitionSpec::OutdoorCampaignDefault(const char* scenePath) noexcept {
    LevelTransitionSpec spec{};
    if (scenePath != nullptr) {
        spec.scenePath = Utf8String(scenePath);
    }
    spec.lightingProfile = SceneLightingProfile::Outdoor;
    spec.enableIbl = true;
    spec.exposureOverride = 1.08F;
    return spec;
}

LevelTransitionSpec LevelTransitionSpec::FromSceneAssetPath(const Utf8String& scenePath) noexcept {
    LevelTransitionSpec spec{};
    spec.scenePath = scenePath;
    spec.spawnPointName = Utf8String("Player");
    if (LooksIndoor(scenePath)) {
        spec.lightingProfile = SceneLightingProfile::Interior;
        spec.enableIbl = false;
        spec.exposureOverride = 0.95F;
    } else {
        spec.lightingProfile = SceneLightingProfile::Outdoor;
        spec.enableIbl = true;
        spec.exposureOverride = 1.08F;
    }
    return spec;
}

void LevelTransitionSpec::ApplyToLitSubmit(LitSceneSubmitOptions& options) const noexcept {
    options.WithLightingProfile(lightingProfile).WithIbl(enableIbl);
    if (exposureOverride > 0.0F) {
        options.WithExposureOverride(exposureOverride);
    }
}

}  // namespace Spark