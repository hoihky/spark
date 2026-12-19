#include "afire/ecs/components/character/Character3DBodyComponent.hpp"

#include "afire/animation/IRootMotionApplicator.hpp"
#include "afire/animation/character/CharacterRootMotionApplicator.hpp"
#include "afire/animation/character/CharacterSimulationPipeline.hpp"
#include "afire/core/Utility.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/animation/RootMotionComponent.hpp"
#include "afire/ecs/components/character/Character3DVisualComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/ecs/GameObject.hpp"

namespace Afire {

void Character3DBodyComponent::OnAttach(GameObject& owner) {
    controller = owner.GetComponent<CharacterController3DComponent>();
    bodyTransform = owner.GetComponent<TransformComponent>();
    motor.Bind(controller, bodyTransform);
}

void Character3DBodyComponent::OnUpdate(
        const FrameTiming& /*timing*/,
        GameObject& /*owner*/,
        IEngineContext& /*context*/) {
    ApplyPostAnimationMotion(*this);
}

void Character3DBodyComponent::WireRootMotion(RootMotionComponent& rootMotionIn) {
    rootMotion = &rootMotionIn;
    auto applicator = MakeUnique<CharacterRootMotionApplicator>(arbitrator);
    rootMotionIn.SetCustomApplicator(UniquePtr<IRootMotionApplicator>(applicator.Release()));
}

void Character3DBodyComponent::BeginAttackRootMotionWindow() noexcept {
    if (attackRootMotionWindowActive) {
        return;
    }
    savedArbitrationMode = arbitrator.GetMode();
    arbitrator.SetMode(MotionArbitrationMode::RootMotionExclusive);
    if (rootMotion != nullptr) {
        rootMotion->SetInPlace(false);
    }
    attackRootMotionWindowActive = true;
}

void Character3DBodyComponent::EndAttackRootMotionWindow() noexcept {
    if (!attackRootMotionWindowActive) {
        return;
    }
    arbitrator.SetMode(savedArbitrationMode);
    if (rootMotion != nullptr) {
        rootMotion->SetInPlace(true);
    }
    attackRootMotionWindowActive = false;
}

Character3DBodyComponent* Character3DBodyComponent::FindOnAncestors(GameObject& from) noexcept {
    for (GameObject* walk = &from; walk != nullptr; walk = walk->GetParent()) {
        if (GameComponent* component = walk->TryGetComponentByKind(ComponentKind::Character3DBody)) {
            return static_cast<Character3DBodyComponent*>(component);
        }
    }
    return nullptr;
}

bool Character3DBodyComponent::ValidateHierarchy() const noexcept {
    if (controller == nullptr || bodyTransform == nullptr) {
        return false;
    }
    if (visualObject == nullptr) {
        return false;
    }
    const Character3DVisualComponent* visual = visualObject->GetComponent<Character3DVisualComponent>();
    if (visual == nullptr || visual->GetBodyObject() == nullptr) {
        return false;
    }
    return visualObject->GetComponent<AnimatorComponent>() != nullptr;
}

}  // namespace Afire
