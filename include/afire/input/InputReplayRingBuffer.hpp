#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"

#include <cstdint>

namespace Afire {

class GameWorld;
class IInput;
class PlayerInputComponent;

/** One semantic action row captured for replay (OPEN_WORLD A4c). */
struct RecordedInputAction {
    Utf8String name{};
    bool isPressed = false;
    bool wasPressedThisFrame = false;
    bool wasReleasedThisFrame = false;
    float axisValue = 0.0F;
};

/** One fixed/sim tick of input: semantic actions + a small hardware snapshot. */
struct SimulationInputTick {
    std::uint64_t tickIndex = 0;
    float mouseDeltaX = 0.0F;
    float mouseDeltaY = 0.0F;
    float scrollDeltaY = 0.0F;
    bool mouseLeftDown = false;
    bool mouseRightDown = false;
    bool mouseMiddleDown = false;
    Array<RecordedInputAction> actions{};
};

/**
 * Ring buffer of input ticks for QA repro, aligned with fixed simulation steps.
 * Mirrors the physics replay ring: capture on live steps, restore for scrubbing.
 */
class InputReplayRingBuffer {
public:
    void SetCapacity(std::size_t frameCapacity) noexcept;
    [[nodiscard]] std::size_t GetCapacity() const noexcept { return capacity; }
    [[nodiscard]] std::size_t GetRecordedFrameCount() const noexcept { return frames.GetSize(); }

    void Clear() noexcept;

    /** Captures hardware deltas from <c>input</c> plus the first enabled <c>PlayerInputComponent</c>. */
    void CaptureFrame(GameWorld& world, const IInput& input, std::uint64_t tickIndex);

    /** Captures only a <c>PlayerInputComponent</c> (no hardware mouse snapshot). */
    void CapturePlayerInput(const PlayerInputComponent& playerInput, std::uint64_t tickIndex);

    [[nodiscard]] bool TryGetFrameFromLatest(std::size_t framesBack, SimulationInputTick& out) const noexcept;

    /**
     * Restores semantic action states onto the first <c>PlayerInputComponent</c> in <c>world</c>.
     * Hardware mouse fields are returned in <c>outTick</c> for callers that drive cameras.
     */
    [[nodiscard]] bool RestoreFrame(
            std::size_t framesBack,
            GameWorld& world,
            SimulationInputTick* outTick = nullptr) const noexcept;

private:
    std::size_t capacity = 128;
    Array<SimulationInputTick> frames{};
};

/**
 * Domain controller for recording / pausing / playing back input ticks (A4c).
 * Pair with physics <c>PhysicsSimulationDomain3D</c> for full sim repro.
 */
class SimulationInputDomain {
public:
    enum class AdvanceMode : std::uint8_t {
        Live = 0,
        Paused = 1,
        ReplayPlayback = 2,
    };

    void SetAdvanceMode(AdvanceMode modeIn) noexcept { mode = modeIn; }
    [[nodiscard]] AdvanceMode GetAdvanceMode() const noexcept { return mode; }
    [[nodiscard]] bool ShouldCaptureLive() const noexcept {
        return mode == AdvanceMode::Live && recordingEnabled;
    }

    void SetRecordingEnabled(bool enabledIn) noexcept { recordingEnabled = enabledIn; }
    [[nodiscard]] bool IsRecordingEnabled() const noexcept { return recordingEnabled; }

    [[nodiscard]] std::uint64_t GetTickIndex() const noexcept { return tickIndex; }
    void ResetTickIndex() noexcept { tickIndex = 0; }

    [[nodiscard]] InputReplayRingBuffer& GetReplayBuffer() noexcept { return replayBuffer; }
    [[nodiscard]] const InputReplayRingBuffer& GetReplayBuffer() const noexcept { return replayBuffer; }

    /** Call once per live fixed step after input has been polled. */
    void OnLiveStepFinished(GameWorld& world, const IInput& input);

    [[nodiscard]] bool PlaybackFrameFromLatest(
            std::size_t framesBack,
            GameWorld& world,
            SimulationInputTick* outTick = nullptr) const noexcept;

private:
    AdvanceMode mode = AdvanceMode::Live;
    bool recordingEnabled = false;
    std::uint64_t tickIndex = 0;
    InputReplayRingBuffer replayBuffer{};
};

}  // namespace Afire
