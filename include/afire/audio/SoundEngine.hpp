#pragma once

#include "afire/audio/ISoundOutput.hpp"
#include "afire/audio/SoundClip.hpp"
#include "afire/audio/SoundMixer.hpp"
#include "afire/core/Array.hpp"
#include "afire/core/UniquePtr.hpp"

namespace Afire {

class VideoRecorder;

/**
 * Facade: owns mixer + platform output (Single Responsibility: games talk to SoundEngine only).
 * Call <c>PumpFrame</c> once per engine frame after simulation.
 */
class SoundEngine {
public:
    [[nodiscard]] bool Startup();
    void Shutdown() noexcept;

    void PumpFrame(float deltaTimeSeconds) noexcept;

    [[nodiscard]] SoundMixer& GetMixer() noexcept { return mixer; }
    [[nodiscard]] const SoundMixer& GetMixer() const noexcept { return mixer; }

    /** Looped or one-shot bed mixed under one-shots (see <c>SoundMixer::SetBackgroundMusic</c>). */
    void SetBackgroundMusic(const SharedPtr<SoundClip>& clip, float volume = 0.32F, bool loop = true) noexcept;

    void ClearBackgroundMusic() noexcept;

    /** When set and active, receives the same 48 kHz stereo mix sent to the device (for MP4 audio). */
    void SetVideoRecorder(VideoRecorder* recorder) noexcept { videoRecorder = recorder; }

    [[nodiscard]] bool IsRunning() const noexcept { return running; }

private:
    void ApplyPendingBackgroundMusic() noexcept;

    SoundMixer mixer{};
    UniquePtr<ISoundOutput> output{};
    Array<float> scratch{};
    VideoRecorder* videoRecorder = nullptr;
    SharedPtr<SoundClip> pendingMusicClip{};
    float pendingMusicVolume = 0.32F;
    bool pendingMusicLoop = true;
    bool hasPendingMusic = false;
    bool running = false;
    static constexpr std::uint32_t kSampleRate = 48000;
    static constexpr std::uint32_t kChannels = 2;
};

}  // namespace Afire
