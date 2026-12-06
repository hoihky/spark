#pragma once

#include "spark/core/Array.hpp"
#include "spark/ecs/GameComponent.hpp"

namespace Spark {

class GameObject;
class IInput;
class InteractableComponent;

/**
 * Press-to-use for FPS: polls <c>InteractableComponent</c> on the same object when visitors overlap
 * a 3D trigger (or are in interactable range). Default key: E.
 */
class Usable3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::Usable3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override;
    void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) override;

    void SetUseKeyCode(int glfwKeyCode) noexcept { useKeyCode = glfwKeyCode; }
    [[nodiscard]] int GetUseKeyCode() const noexcept { return useKeyCode; }

    void SetEnabled(bool value) noexcept { enabled = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

private:
    void RefreshOverlappingVisitors(GameObject& owner) noexcept;
    void PollUseInput(IInput& input, GameObject& owner) noexcept;

    Array<GameObject*> overlappingVisitors{};
    int useKeyCode = 69;
    bool enabled = true;
};

}  // namespace Spark