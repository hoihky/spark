#include <gtest/gtest.h>

#include "afire/audio/ProceduralSoundPresets.hpp"
#include "afire/audio/SoundClip.hpp"

TEST(ProceduralSound, GeneratorsProduceAudio) {
    const Afire::SharedPtr<Afire::SoundClip> sweep = Afire::SoundClip::CreateToneSweep(200.0F, 800.0F, 0.05F, 0.2F);
    ASSERT_TRUE(sweep);
    EXPECT_GT(sweep->GetFrameCount(), 0U);

    const Afire::SharedPtr<Afire::SoundClip> noise = Afire::SoundClip::CreateNoiseBurst(0.04F, 0.18F, 1200.0F);
    ASSERT_TRUE(noise);
    EXPECT_GT(noise->GetFrameCount(), 0U);

    const Afire::SharedPtr<Afire::SoundClip> chime = Afire::SoundClip::CreateLayeredChime(440.0F, 660.0F, 0.08F, 0.2F);
    ASSERT_TRUE(chime);
    EXPECT_GT(chime->GetFrameCount(), 0U);
}

TEST(ProceduralSound, PresetsAreCached) {
    const Afire::SharedPtr<Afire::SoundClip> a = Afire::ProceduralSoundPresets::Get(Afire::ProceduralSoundPreset::Jump);
    const Afire::SharedPtr<Afire::SoundClip> b = Afire::ProceduralSoundPresets::Get(Afire::ProceduralSoundPreset::Jump);
    ASSERT_TRUE(a);
    EXPECT_EQ(a.Get(), b.Get());
}
