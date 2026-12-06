#include "spark/ecs/components/gameplay/Usable3DComponent.hpp"

#include "spark/ecs/components/gameplay/InteractableComponent.hpp"
#include "spark/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/Signal.hpp"
#include "spark/engine/IEngineContext.hpp"
#include "spark/engine/IInput.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace Spark {

namespace {

bool ArrayContainsGameObject(const Array<GameObject*>& list, const GameObject* object) noexcept {
    for (std::size_t i = 0; i < list.GetSize(); ++i) {
        if (list[i] == object) {
            return true;
        }
    }
    return false;
}

void RemoveGameObject(Array<GameObject*>& list, const GameObject* object) noexcept {
    for (std::size_t i = 0; i < list.GetSize(); ++i) {
        if (list[i] == object) {
            list.RemoveAt(i);
            return;
        }
    }
}

}  // namespace

void Usable3DComponent::OnSignal(GameObject& /*owner*/, const SignalId id, const SignalPayload& payload) {
    if (!enabled) {
        return;
    }
    GameObject* other = const_cast<GameObject*>(static_cast<const GameObject*>(payload.ptr));
    if (other == nullptr) {
        return;
    }
    if (id == SignalId::Physics3DTriggerEnter) {
        if (!ArrayContainsGameObject(overlappingVisitors, other)) {
            overlappingVisitors.PushBack(other);
        }
        return;
    }
    if (id == SignalId::Physics3DTriggerExit) {
        RemoveGameObject(overlappingVisitors, other);
    }
}

void Usable3DComponent::RefreshOverlappingVisitors(GameObject& owner) noexcept {
    const TriggerVolume3DComponent* trigger = owner.GetComponent<TriggerVolume3DComponent>();
    if (trigger == nullptr) {
        return;
    }
    GameWorld& world = owner.GetWorld();
    const Array<std::uint64_t>& ids = trigger->GetOverlappingIds();
    for (std::size_t i = 0; i < ids.GetSize(); ++i) {
        GameObject* visitor = world.FindGameObjectById(ids[i]);
        if (visitor == nullptr || !ArrayContainsGameObject(overlappingVisitors, visitor)) {
            if (visitor != nullptr) {
                overlappingVisitors.PushBack(visitor);
            }
        }
    }
    for (std::size_t i = 0; i < overlappingVisitors.GetSize();) {
        GameObject* visitor = overlappingVisitors[i];
        if (visitor == nullptr || !trigger->IsOverlapping(*visitor)) {
            overlappingVisitors.RemoveAt(i);
        } else {
            ++i;
        }
    }
}

void Usable3DComponent::PollUseInput(IInput& input, GameObject& owner) noexcept {
    if (!input.IsKeyPressedThisFrame(useKeyCode)) {
        return;
    }
    InteractableComponent* interact = owner.GetComponent<InteractableComponent>();
    if (interact == nullptr || !interact->IsEnabled()) {
        return;
    }
    for (std::size_t i = 0; i < overlappingVisitors.GetSize(); ++i) {
        GameObject* visitor = overlappingVisitors[i];
        if (visitor == nullptr) {
            continue;
        }
        if (interact->CanInteract(*visitor)) {
            interact->TryInteract(*visitor);
            return;
        }
    }

    GameWorld& world = owner.GetWorld();
    bool interacted = false;
    world.Entities().ForEachActive([&](GameObject* candidate) {
        if (interacted || candidate == nullptr || candidate == &owner) {
            return;
        }
        if (interact->CanInteract(*candidate)) {
            interact->TryInteract(*candidate);
            interacted = true;
        }
    });
}

void Usable3DComponent::OnUpdate(
        const FrameTiming& /*timing*/,
        GameObject& owner,
        IEngineContext& context) {
    if (!enabled) {
        return;
    }
    RefreshOverlappingVisitors(owner);
    PollUseInput(context.GetInput(), owner);
}

}  // namespace Spark