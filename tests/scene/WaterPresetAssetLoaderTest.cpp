#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/scene/water/GerstnerWaveSurface.hpp"
#include "afire/scene/water/WaterPresetAssetLoader.hpp"
#include "afire/scene/water/WaterWaveSettings.hpp"

TEST(WaterPresetAssetLoaderTest, LoadsCalmLakeAssetFromDisk) {
    const Afire::AssetLoadOutcome<Afire::WaterPresetAsset> outcome =
            Afire::WaterPresetAssetLoader::TryLoadFromFile("calm_lake");
    ASSERT_TRUE(outcome.ok);
    EXPECT_EQ(outcome.value.presetId, Afire::WaterWavePresetId::CalmLake);
    EXPECT_EQ(outcome.value.settings.GetActiveWaveCount(), 3U);
    EXPECT_FLOAT_EQ(outcome.value.settings.GetWave(0).amplitude, 0.045F);
}

TEST(WaterPresetAssetLoaderTest, PresetLoaderMatchesFromSettingsFactory) {
    const Afire::WaterWaveSettings fromAsset =
            Afire::WaterPresetAssetLoader::TryLoadPreset(Afire::WaterWavePresetId::StormySea).value.settings;
    const Afire::WaterWaveSettings fromFactory =
            Afire::WaterWaveSettings::FromPreset(Afire::WaterWavePresetId::StormySea);
    EXPECT_EQ(fromAsset.GetActiveWaveCount(), fromFactory.GetActiveWaveCount());
    EXPECT_FLOAT_EQ(fromAsset.GetWave(0).wavelength, fromFactory.GetWave(0).wavelength);
    EXPECT_FLOAT_EQ(fromAsset.GetWave(3).steepness, fromFactory.GetWave(3).steepness);
}

TEST(WaterPresetAssetLoaderTest, GlobalWindSpeedScalesWaveSpeed) {
    const Afire::WaterWaveSettings calm = Afire::WaterWaveSettings::FromPreset(Afire::WaterWavePresetId::CalmLake, 2.0F);
    EXPECT_FLOAT_EQ(calm.GetGlobalWindSpeed(), 2.0F);
    EXPECT_FLOAT_EQ(calm.GetWave(0).speed, 1.10F);
}
