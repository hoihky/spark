#pragma once

#include "afire/scene/water/WaterWavePresetId.hpp"
#include "afire/scene/water/WaterWaveSettings.hpp"

namespace Afire {

/** Disk-backed Gerstner preset (see <c>assets/water/</c> and <c>.afirewater</c> files). */
struct WaterPresetAsset {
    WaterWavePresetId presetId = WaterWavePresetId::CalmLake;
    WaterWaveSettings settings{};
};

}  // namespace Afire
