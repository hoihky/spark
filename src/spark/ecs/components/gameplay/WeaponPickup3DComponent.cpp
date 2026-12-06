#include "spark/ecs/components/gameplay/WeaponPickup3DComponent.hpp"

#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "spark/ecs/components/gameplay/WeaponLoadout3DComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/Signal.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace Spark {

void WeaponPickup3DComponent::GrantToVisitor(GameObject& owner, GameObject& visitor) noexcept {
    HitscanWeapon3DComponent* visitorWeapon = visitor.GetComponent<HitscanWeapon3DComponent>();
    if (visitorWeapon == nullptr) {
        return;
    }

    WeaponLoadout3DComponent::Slot slot{};
    slot.occupied = true;
    slot.weaponId = weaponId;
    if (useTemplateFromOwner) {
        if (const HitscanWeapon3DComponent* templateWeapon = owner.GetComponent<HitscanWeapon3DComponent>()) {
            slot.damage = templateWeapon->damage;
            slot.maxRangeM = templateWeapon->maxRangeM;
            slot.fireCooldownSeconds = templateWeapon->fireCooldownSeconds;
            slot.reloadSeconds = templateWeapon->reloadSeconds;
            slot.magCapacity = templateWeapon->magCapacity;
            slot.reserveCapacity = templateWeapon->reserveCapacity;
        }
    } else if (HitscanWeapon3DComponent* inlineWeapon = owner.GetComponent<HitscanWeapon3DComponent>()) {
        slot.damage = inlineWeapon->damage;
        slot.maxRangeM = inlineWeapon->maxRangeM;
        slot.fireCooldownSeconds = inlineWeapon->fireCooldownSeconds;
        slot.reloadSeconds = inlineWeapon->reloadSeconds;
        slot.magCapacity = inlineWeapon->magCapacity;
        slot.reserveCapacity = inlineWeapon->reserveCapacity;
    }

    WeaponLoadout3DComponent* loadout = visitor.GetComponent<WeaponLoadout3DComponent>();
    if (loadout == nullptr) {
        loadout = visitor.AddComponent<WeaponLoadout3DComponent>();
        loadout->InitializeDefaultSlot(slot.weaponId.CStr());
    }
    const int slotIndex = loadout->AddOrReplaceSlot(slot);
    if (slotIndex >= 0) {
        loadout->TryEquipSlot(slotIndex, *visitorWeapon);
    }

    if (pickupOnce) {
        consumed = true;
    }
    if (destroyOwnerOnPickup) {
        owner.GetWorld().DestroyGameObject(&owner);
    }
}

void WeaponPickup3DComponent::OnSignal(GameObject& owner, const SignalId id, const SignalPayload& payload) {
    if (!enabled || (pickupOnce && consumed) || id != SignalId::Physics3DTriggerEnter) {
        return;
    }
    GameObject* visitor = const_cast<GameObject*>(static_cast<const GameObject*>(payload.ptr));
    if (visitor == nullptr) {
        return;
    }
    if (visitor->GetComponent<HitscanWeapon3DComponent>() == nullptr) {
        return;
    }
    GrantToVisitor(owner, *visitor);
}

}  // namespace Spark