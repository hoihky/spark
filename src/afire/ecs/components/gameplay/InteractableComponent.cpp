#include "afire/ecs/components/gameplay/InteractableComponent.hpp"

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/ecs/components/physics/2d/TriggerVolume2DComponent.hpp"
#include "afire/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "afire/ecs/GameObject.hpp"

#include <cmath>
#include <cstring>

namespace Afire {

void InteractableComponent::SetPromptText(const char* text) noexcept {
    promptText = Utf8String(text != nullptr ? text : "Interact");
}

void InteractableComponent::SetInteractionRadius(const float radius) noexcept {
    interactionRadius = (radius > 0.01F) ? radius : 1.25F;
}

void InteractableComponent::SetRequiredInstigatorTag(const char* tag) noexcept {
    requiredInstigatorTag = Utf8String(tag != nullptr ? tag : "");
}

bool InteractableComponent::IsInstigatorInRange(const GameObject& instigator) const noexcept {
    const GameObject* owner = GetOwner();
    if (owner == nullptr) {
        return false;
    }
    if (const auto* volume = owner->GetComponent<TriggerVolume2DComponent>()) {
        return volume->IsOverlapping(instigator);
    }
    if (const auto* volume3d = owner->GetComponent<TriggerVolume3DComponent>()) {
        return volume3d->IsOverlapping(instigator);
    }
    const TransformComponent* ownerTr = owner->GetComponent<TransformComponent>();
    const TransformComponent* instigatorTr = instigator.GetComponent<TransformComponent>();
    if (ownerTr == nullptr || instigatorTr == nullptr) {
        return false;
    }
    const Vector3 ownerPos = ownerTr->GetLocalTransform().translation;
    const Vector3 instigatorPos = instigatorTr->GetLocalTransform().translation;
    const float dx = instigatorPos.x - ownerPos.x;
    const float dy = instigatorPos.y - ownerPos.y;
    const float dz = instigatorPos.z - ownerPos.z;
    const float r2 = interactionRadius * interactionRadius;
    return dx * dx + dy * dy + dz * dz <= r2;
}

bool InteractableComponent::CanInteract(const GameObject& instigator) const noexcept {
    if (!enabled) {
        return false;
    }
    if (!requiredInstigatorTag.IsEmpty()) {
        if (std::strcmp(instigator.GetTag().CStr(), requiredInstigatorTag.CStr()) != 0) {
            return false;
        }
    }
    return IsInstigatorInRange(instigator);
}

bool InteractableComponent::TryInteract(GameObject& instigator) noexcept {
    if (!CanInteract(instigator)) {
        return false;
    }
    if (onInteract) {
        onInteract(instigator);
    }
    return true;
}

}  // namespace Afire
