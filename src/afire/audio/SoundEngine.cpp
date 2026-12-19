#include "afire/audio/SoundEngine.hpp"
#include "afire/audio/ISoundOutput.hpp"
#include "afire/media/VideoRecorder.hpp"

#include "afire/core/Utility.hpp"
#include "afire/core/UniquePtr.hpp"

#include <cmath>

namespace Afire {

namespace {

class NullSoundOutput final : public ISoundOutput {
public:
    bool Start(std::uint32_t /*sampleRate*/, std::uint32_t /*channels*/) override { return true; }

    void Stop() noexcept override {}

    void SubmitInterleavedFloat(const float* /*samples*/, std::size_t /*frameCount*/) noexcept override {}
};

}  // namespace

void SoundEngine::SetBackgroundMusic(const SharedPtr<SoundClip>& clip, const float volume, const bool loop) noexcept {
    // Allow queueing before Startup() — Engine used to attach games before audio was running,
    // and ScriptHost demos start BGM in OnAttach. Mixer Configure() clears active music, so
    // pending is applied after Configure in Startup().
    pendingMusicClip = clip;
    pendingMusicVolume = volume;
    pendingMusicLoop = loop;
    hasPendingMusic = static_cast<bool>(clip);
    if (!running) {
        return;
    }
    if (!hasPendingMusic) {
        mixer.ClearBackgroundMusic();
        return;
    }
    mixer.SetBackgroundMusic(clip, volume, loop);
}

void SoundEngine::ClearBackgroundMusic() noexcept {
    hasPendingMusic = false;
    pendingMusicClip.Reset();
    pendingMusicVolume = 0.32F;
    pendingMusicLoop = true;
    if (!running) {
        return;
    }
    mixer.ClearBackgroundMusic();
}

void SoundEngine::ApplyPendingBackgroundMusic() noexcept {
    if (!hasPendingMusic) {
        return;
    }
    if (!pendingMusicClip) {
        hasPendingMusic = false;
        mixer.ClearBackgroundMusic();
        return;
    }
    mixer.SetBackgroundMusic(pendingMusicClip, pendingMusicVolume, pendingMusicLoop);
}

bool SoundEngine::Startup() {
    if (running) {
        return true;
    }
    output = CreatePlatformSoundOutput();
    if (!output) {
        output.Reset(MakeUnique<NullSoundOutput>().Release());
    }
    if (!output->Start(kSampleRate, kChannels)) {
        output.Reset();
        output.Reset(MakeUnique<NullSoundOutput>().Release());
        if (!output->Start(kSampleRate, kChannels)) {
            return false;
        }
    }
    mixer.Configure(kSampleRate, 48);
    scratch.Clear();
    scratch.Reserve(8192);
    running = true;
    ApplyPendingBackgroundMusic();
    return true;
}

void SoundEngine::Shutdown() noexcept {
    if (!running) {
        return;
    }
    mixer.StopAll();
    if (output) {
        output->Stop();
    }
    output.Reset();
    scratch.Clear();
    running = false;
}

void SoundEngine::PumpFrame(const float deltaTimeSeconds) noexcept {
    if (!running || !output) {
        return;
    }
    const float dt = deltaTimeSeconds > 0.0F ? deltaTimeSeconds : (1.0F / 60.0F);
    std::size_t frames = static_cast<std::size_t>(static_cast<double>(kSampleRate) * static_cast<double>(dt) + 0.5);
    if (frames < 1U) {
        frames = 1U;
    }
    if (frames > 4096U) {
        frames = 4096U;
    }
    const std::size_t floats = frames * 2U;
    scratch.Clear();
    for (std::size_t i = 0; i < floats; ++i) {
        scratch.PushBack(0.0F);
    }
    mixer.MixAdd(scratch.GetData(), frames);
    if (videoRecorder != nullptr && videoRecorder->IsActive()) {
        videoRecorder->AppendAudioInterleavedFloat(scratch.GetData(), frames);
    }
    output->SubmitInterleavedFloat(scratch.GetData(), frames);
}

}  // namespace Afire
