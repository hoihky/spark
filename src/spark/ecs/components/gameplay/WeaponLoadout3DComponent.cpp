#include "spark/ecs/components/gameplay/WeaponLoadout3DComponent.hpp"

#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"

#include <algorithm>

namespace Spark {

void WeaponLoadout3DComponent::InitializeDefaultSlot(const char* weaponId) noexcept {
    slots[0].occupied = true;
    slots[0].weaponId = Utf8String(weaponId != nullptr ? weaponId : "rifle");
    slotCount = 1;
    activeSlot = 0;
}

void WeaponLoadout3DComponent::ApplySlotToWeapon(
        const Slot& slot,
        HitscanWeapon3DComponent& weapon) noexcept {
    weapon.damage = slot.damage;
    weapon.maxRangeM = slot.maxRangeM;
    weapon.fireCooldownSeconds = slot.fireCooldownSeconds;
    weapon.reloadSeconds = slot.reloadSeconds;
    weapon.magCapacity = slot.magCapacity;
    weapon.reserveCapacity = slot.reserveCapacity;
    weapon.ResetAmmoFromCapacity();
}

bool WeaponLoadout3DComponent::TryEquipSlot(const int slotIndex, HitscanWeapon3DComponent& weapon) noexcept {
    if (slotIndex < 0 || slotIndex >= kMaxSlots) {
        return false;
    }
    const Slot& slot = slots[static_cast<std::size_t>(slotIndex)];
    if (!slot.occupied) {
        return false;
    }
    activeSlot = slotIndex;
    ApplySlotToWeapon(slot, weapon);
    return true;
}

int WeaponLoadout3DComponent::AddOrReplaceSlot(const Slot& slot) noexcept {
    for (int i = 0; i < kMaxSlots; ++i) {
        if (slots[static_cast<std::size_t>(i)].occupied && slots[static_cast<std::size_t>(i)].weaponId == slot.weaponId) {
            slots[static_cast<std::size_t>(i)] = slot;
            slots[static_cast<std::size_t>(i)].occupied = true;
            return i;
        }
    }
    for (int i = 0; i < kMaxSlots; ++i) {
        if (!slots[static_cast<std::size_t>(i)].occupied) {
            slots[static_cast<std::size_t>(i)] = slot;
            slots[static_cast<std::size_t>(i)].occupied = true;
            slotCount = std::max(slotCount, i + 1);
            return i;
        }
    }
    return -1;
}

bool WeaponLoadout3DComponent::TryCycleNext(HitscanWeapon3DComponent& weapon) noexcept {
    if (slotCount <= 1) {
        return false;
    }
    for (int step = 1; step <= kMaxSlots; ++step) {
        const int next = (activeSlot + step) % kMaxSlots;
        if (TryEquipSlot(next, weapon)) {
            return true;
        }
    }
    return false;
}

}  // namespace Spark