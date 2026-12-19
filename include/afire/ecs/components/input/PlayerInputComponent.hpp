#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameComponent.hpp"

namespace Afire {

class GameObject;
class IInput;
class InputAction;
class InputActionMapComponent;
struct RecordedInputAction;

/** Per-action runtime state updated each frame by <c>PlayerInputComponent</c>. */
class InputActionRuntimeState final {
public:
    [[nodiscard]] const Utf8String& GetName() const noexcept { return name; }
    void SetName(const Utf8String& value) noexcept { name = value; }

    [[nodiscard]] bool IsPressed() const noexcept { return isPressed; }
    [[nodiscard]] bool WasPressedThisFrame() const noexcept { return wasPressedThisFrame; }
    [[nodiscard]] bool WasReleasedThisFrame() const noexcept { return wasReleasedThisFrame; }
    [[nodiscard]] float GetAxisValue() const noexcept { return axisValue; }

    void ApplySample(const class InputActionSample& sample) noexcept;

    void ApplyRecorded(
            bool pressed,
            bool pressedEdge,
            bool releasedEdge,
            float axis) noexcept {
        isPressed = pressed;
        wasPressedThisFrame = pressedEdge;
        wasReleasedThisFrame = releasedEdge;
        axisValue = axis;
    }

private:
    friend class PlayerInputComponent;

    Utf8String name{};
    bool isPressed = false;
    bool wasPressedThisFrame = false;
    bool wasReleasedThisFrame = false;
    float axisValue = 0.0F;
};

/**
 * Polls <c>IInput</c> through a sibling <c>InputActionMapComponent</c> and exposes semantic queries.
 * Emits <c>SignalId::InputActionTriggered</c> on action edges (Command / Observer).
 */
class PlayerInputComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::PlayerInput;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] int UpdatePriority() const noexcept override { return 50; }

    void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) override;

    /** Polls hardware input immediately (call before gameplay when update order is custom). */
    void Refresh(GameObject& owner, IEngineContext& context);

    void SetActionMap(InputActionMapComponent* mapIn) noexcept { actionMap = mapIn; }
    [[nodiscard]] InputActionMapComponent* GetActionMap() const noexcept { return actionMap; }

    [[nodiscard]] bool IsActionPressed(const char* actionName) const noexcept;

    [[nodiscard]] bool WasActionPressedThisFrame(const char* actionName) const noexcept;
    [[nodiscard]] bool WasActionReleasedThisFrame(const char* actionName) const noexcept;
    [[nodiscard]] float GetActionAxis1D(const char* actionName) const noexcept;

    /** Snapshot semantic action states for <c>InputReplayRingBuffer</c> (OPEN_WORLD A4c). */
    void CaptureRecordedActions(Array<RecordedInputAction>& out) const;

    /** Apply a recorded semantic frame (playback). Unknown action names are ignored. */
    void ApplyRecordedActions(const Array<RecordedInputAction>& actions) noexcept;

private:
    InputActionMapComponent* actionMap = nullptr;
    Array<InputActionRuntimeState> runtimeStates{};

    [[nodiscard]] InputActionRuntimeState* FindRuntimeState(const char* actionName) noexcept;
    [[nodiscard]] const InputActionRuntimeState* FindRuntimeState(const char* actionName) const noexcept;
    void SyncRuntimeStates(const InputActionMapComponent& map);
    void PollAction(GameObject& owner, const InputAction& action, InputActionRuntimeState& state, IInput& input) noexcept;
};

}  // namespace Afire
