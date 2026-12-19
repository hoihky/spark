#include <gtest/gtest.h>

#include "afire/scene/water/WaterWaveDirection.hpp"
#include "afire/scene/water/WaterWaveSettings.hpp"

TEST(WaterWaveDirectionTest, RotatesPrimarySwellToTarget) {
    Afire::WaterWaveSettings settings = Afire::WaterWaveSettings::FromPreset(Afire::WaterWavePresetId::CalmLake);
    ASSERT_GE(settings.GetActiveWaveCount(), 1U);

    const Afire::GerstnerWave& before = settings.GetWave(0);
    EXPECT_GT(before.direction.x, 0.9F);

    Afire::WaterWaveDirection::RotateSettingsToPrimarySwell(settings, {-1.0F, 0.0F});

    const Afire::GerstnerWave& after = settings.GetWave(0);
    EXPECT_LT(after.direction.x, -0.99F);
    EXPECT_NEAR(after.direction.y, 0.0F, 1.0e-3F);
}
