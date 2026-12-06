#include "spark/ecs/components/world/CheckpointVolume3DComponent.hpp"

#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "spark/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "spark/ecs/components/world/LastCheckpoint3DComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/Signal.hpp"

namespace Spark {

void CheckpointVolume3DComponent::OnSignal(GameObject& owner, const SignalId id, const SignalPayload& payload) {
    if (!enabled || id != SignalId::Physics3DTriggerEnter) {
        return;
    }
    GameObject* visitor = const_cast<GameObject*>(static_cast<const GameObject*>(payload.ptr));
    if (visitor == nullptr) {
        return;
    }
    if (visitor->GetComponent<CharacterController3DComponent>() == nullptr
        && visitor->GetComponent<HitscanWeapon3DComponent>() == nullptr) {
        return;
    }

    LastCheckpoint3DComponent* state = visitor->GetComponent<LastCheckpoint3DComponent>();
    if (state == nullptr) {
        state = visitor->AddComponent<LastCheckpoint3DComponent>();
    }
    state->SetCheckpointName(checkpointName.CStr());
    if (!mapPath.IsEmpty()) {
        state->SetMapPath(mapPath.CStr());
    }

    const TransformComponent* visitorTransform = visitor->GetComponent<TransformComponent>();
    if (visitorTransform != nullptr) {
        state->SetFeetPose(
                visitorTransform->GetLocalTransform().translation,
                visitorTransform->GetLocalTransform().rotation);
    }
    (void)owner;
}

}  // namespace Spark