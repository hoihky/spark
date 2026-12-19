#pragma once

#include "afire/scene/assets/AssetLoadOutcome.hpp"
#include "afire/scene/water/WaterPresetAsset.hpp"
#include "afire/scene/water/WaterWavePresetId.hpp"

namespace Afire {

/** Loads <c>.afirewater</c> wave preset files from the assets tree. */
class WaterPresetAssetLoader final {
public:
    [[nodiscard]] static AssetLoadOutcome<WaterPresetAsset> TryLoadFromFile(const char* path);

    [[nodiscard]] static AssetLoadOutcome<WaterPresetAsset> TryLoadPreset(WaterWavePresetId presetId) noexcept;

    [[nodiscard]] static const char* PresetFileName(WaterWavePresetId presetId) noexcept;

    [[nodiscard]] static Utf8String ResolveReadablePath(const char* keyOrPath);
};

}  // namespace Afire
