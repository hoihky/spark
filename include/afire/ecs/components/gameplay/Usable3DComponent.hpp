#pragma once

#include "afire/core/Array.hpp"
#include "afire/ecs/GameComponent.hpp"

namespace Afire {

class GameObject;

/**
 * Marks a 3D usable prop and tracks trigger overlap visitors for prompts.
 * Interact press belongs to <c>world.Gameplay().InteractPress</c> (paired with
 * sibling <c>InteractableComponent</c>), not a second key poll on this component.
 */
class Usable3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::Usable3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override;
    void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) override;

    /** Authored hint / snapshot field; session uses this key via InteractPress. */
    void SetUseKeyCode(int glfwKeyCode) noexcept { useKeyCode = glfwKeyCode; }
    [[nodiscard]] int GetUseKeyCode() const noexcept { return useKeyCode; }

    void SetEnabled(bool value) noexcept { enabled = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

    [[nodiscard]] const Array<GameObject*>& GetOverlappingVisitors() const noexcept {
        return overlappingVisitors;
    }

private:
    void RefreshOverlappingVisitors(GameObject& owner) noexcept;

    Array<GameObject*> overlappingVisitors{};
    int useKeyCode = 69;
    bool enabled = true;
};

}  // namespace Afire
