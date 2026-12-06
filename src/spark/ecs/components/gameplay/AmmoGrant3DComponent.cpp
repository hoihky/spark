#include "spark/ecs/components/gameplay/AmmoGrant3DComponent.hpp"

#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/Signal.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace Spark {

void AmmoGrant3DComponent::OnSignal(GameObject& owner, const SignalId id, const SignalPayload& payload) {
    if (!enabled || (grantOnce && consumed) || id != SignalId::Physics3DTriggerEnter) {
        return;
    }
    GameObject* visitor = const_cast<GameObject*>(static_cast<const GameObject*>(payload.ptr));
    if (visitor == nullptr) {
        return;
    }
    HitscanWeapon3DComponent* weapon = visitor->GetComponent<HitscanWeapon3DComponent>();
    if (weapon == nullptr) {
        return;
    }
    weapon->GrantAmmo(magazineAmmo, reserveAmmo);
    if (grantOnce) {
        consumed = true;
    }
    if (destroyOwnerOnGrant) {
        owner.GetWorld().DestroyGameObject(&owner);
    }
}

}  // namespace Spark