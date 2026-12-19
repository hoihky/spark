#include "afire/input/InputReplayRingBuffer.hpp"

#include "afire/ecs/components/input/PlayerInputComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/IInput.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <algorithm>

namespace Afire {
namespace {

[[nodiscard]] PlayerInputComponent* FindFirstPlayerInput(GameWorld& world) noexcept {
    PlayerInputComponent* found = nullptr;
    world.Entities().ForEachActive([&](GameObject* object) {
        if (found != nullptr || object == nullptr) {
            return;
        }
        if (PlayerInputComponent* input = object->GetComponent<PlayerInputComponent>()) {
            found = input;
        }
    });
    return found;
}

[[nodiscard]] const PlayerInputComponent* FindFirstPlayerInputConst(const GameWorld& world) noexcept {
    const PlayerInputComponent* found = nullptr;
    world.Entities().ForEachActive([&](GameObject* object) {
        if (found != nullptr || object == nullptr) {
            return;
        }
        if (const PlayerInputComponent* input = object->GetComponent<PlayerInputComponent>()) {
            found = input;
        }
    });
    return found;
}

}  // namespace

void InputReplayRingBuffer::SetCapacity(const std::size_t frameCapacity) noexcept {
    capacity = std::max<std::size_t>(1, frameCapacity);
    while (frames.GetSize() > capacity) {
        frames.RemoveAt(0);
    }
}

void InputReplayRingBuffer::Clear() noexcept {
    frames.Clear();
}

void InputReplayRingBuffer::CapturePlayerInput(
        const PlayerInputComponent& playerInput,
        const std::uint64_t tickIndex) {
    SimulationInputTick tick{};
    tick.tickIndex = tickIndex;
    playerInput.CaptureRecordedActions(tick.actions);
    if (frames.GetSize() >= capacity) {
        frames.RemoveAt(0);
    }
    frames.PushBack(MoveTemp(tick));
}

void InputReplayRingBuffer::CaptureFrame(
        GameWorld& world,
        const IInput& input,
        const std::uint64_t tickIndex) {
    SimulationInputTick tick{};
    tick.tickIndex = tickIndex;
    tick.mouseDeltaX = input.GetMouseDeltaX();
    tick.mouseDeltaY = input.GetMouseDeltaY();
    tick.scrollDeltaY = input.GetScrollDeltaY();
    tick.mouseLeftDown = input.IsMouseButtonDown(0);
    tick.mouseRightDown = input.IsMouseButtonDown(1);
    tick.mouseMiddleDown = input.IsMouseButtonDown(2);
    if (const PlayerInputComponent* player = FindFirstPlayerInputConst(world)) {
        player->CaptureRecordedActions(tick.actions);
    }
    if (frames.GetSize() >= capacity) {
        frames.RemoveAt(0);
    }
    frames.PushBack(MoveTemp(tick));
}

bool InputReplayRingBuffer::TryGetFrameFromLatest(
        const std::size_t framesBack,
        SimulationInputTick& out) const noexcept {
    if (frames.IsEmpty() || framesBack >= frames.GetSize()) {
        return false;
    }
    const std::size_t index = frames.GetSize() - 1U - framesBack;
    out = frames[index];
    return true;
}

bool InputReplayRingBuffer::RestoreFrame(
        const std::size_t framesBack,
        GameWorld& world,
        SimulationInputTick* outTick) const noexcept {
    SimulationInputTick tick{};
    if (!TryGetFrameFromLatest(framesBack, tick)) {
        return false;
    }
    if (PlayerInputComponent* player = FindFirstPlayerInput(world)) {
        player->ApplyRecordedActions(tick.actions);
    }
    if (outTick != nullptr) {
        *outTick = MoveTemp(tick);
    }
    return true;
}

void SimulationInputDomain::OnLiveStepFinished(GameWorld& world, const IInput& input) {
    if (!ShouldCaptureLive()) {
        return;
    }
    replayBuffer.CaptureFrame(world, input, tickIndex);
    ++tickIndex;
}

bool SimulationInputDomain::PlaybackFrameFromLatest(
        const std::size_t framesBack,
        GameWorld& world,
        SimulationInputTick* outTick) const noexcept {
    return replayBuffer.RestoreFrame(framesBack, world, outTick);
}

}  // namespace Afire
