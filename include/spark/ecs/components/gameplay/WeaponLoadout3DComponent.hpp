#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/ecs/GameComponent.hpp"

namespace Spark {

class HitscanWeapon3DComponent;

/** Up to four authored hitscan loadout slots on the player; one active at a time. */
class WeaponLoadout3DComponent final : public GameComponent {
public:
    static constexpr int kMaxSlots = 4;
    static constexpr ComponentKind TypeKind = ComponentKind::WeaponLoadout3D;

    struct Slot {
        bool occupied = false;
        Utf8String weaponId{};
        float damage = 34.0F;
        float maxRangeM = 120.0F;
        float fireCooldownSeconds = 0.12F;
        float reloadSeconds = 1.35F;
        int magCapacity = 24;
        int reserveCapacity = 96;
    };

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void InitializeDefaultSlot(const char* weaponId) noexcept;

    [[nodiscard]] int GetActiveSlot() const noexcept { return activeSlot; }
    bool TryEquipSlot(int slotIndex, HitscanWeapon3DComponent& weapon) noexcept;

    [[nodiscard]] int AddOrReplaceSlot(const Slot& slot) noexcept;
    [[nodiscard]] const Slot& GetSlot(int index) const noexcept { return slots[static_cast<std::size_t>(index)]; }

    bool TryCycleNext(HitscanWeapon3DComponent& weapon) noexcept;

private:
    void ApplySlotToWeapon(const Slot& slot, HitscanWeapon3DComponent& weapon) noexcept;

    Slot slots[kMaxSlots]{};
    int activeSlot = 0;
    int slotCount = 0;
};

}  // namespace Spark