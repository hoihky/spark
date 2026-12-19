#pragma once

#include "afire/math/Vector2.hpp"
#include "afire/scene/water/WaterWaveSettings.hpp"

namespace Afire {

/** Rotates Gerstner wave travel axes (shared by presets and gameplay). */
class WaterWaveDirection {
public:
    /**
     * Rotates every active wave so wave 0's travel direction matches @p travelDirectionWorldXZ.
     * @p travelDirectionWorldXZ is the direction crests move on the XZ plane (not "from" wind).
     */
    static void RotateSettingsToPrimarySwell(WaterWaveSettings& settings, Vector2 travelDirectionWorldXZ) noexcept;
};

}  // namespace Afire
