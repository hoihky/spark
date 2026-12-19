#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/media/VideoRecordingSettings.hpp"

namespace Afire {

/** Optional main-loop configuration (CLI flags, auto-record, etc.). */
struct EngineRunOptions {
    /** When non-empty, recording starts immediately on the first frame. */
    Utf8String autoRecordPath;
    VideoRecordingPreset recordPreset = VideoRecordingPreset::Native;
    std::uint32_t recordFps = 60;
    std::uint32_t videoBitrate = 8'000'000;
    std::uint32_t audioBitrate = 128'000;
    bool recordWatermark = true;
};

}  // namespace Afire
