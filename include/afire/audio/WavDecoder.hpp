#pragma once

#include "afire/audio/SoundClip.hpp"
#include "afire/core/SharedPtr.hpp"

namespace Afire {

/** Loads PCM WAV (16-bit LE, mono or stereo) into stereo float interleaved at native rate. For Ogg/MP3 use
 * <c>TryLoadSoundClipFromFile</c> in <c>afire/audio/SoundFileLoader.hpp</c>. */
[[nodiscard]] SharedPtr<SoundClip> TryLoadSoundClipFromWavFile(const char* path);

}  // namespace Afire
