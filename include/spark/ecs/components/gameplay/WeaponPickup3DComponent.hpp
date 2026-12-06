#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/ecs/GameComponent.hpp"

namespace Spark {

class HitscanWeapon3DComponent;

/**
 * Trigger pickup: equips a weapon into visitor <c>WeaponLoadout3DComponent</c> + active
 * <c>HitscanWeapon3DComponent</c>. Uses sibling template <c>HitscanWeapon3DComponent</c> when present.
 */
class WeaponPickup3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::WeaponPickup3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override;

    void SetWeaponId(const char* id) noexcept { weaponId = Utf8String(id != nullptr ? id : "pickup"); }
    [[nodiscard]] const Utf8String& GetWeaponId() const noexcept { return weaponId; }

    void SetUseTemplateFromOwner(bool value) noexcept { useTemplateFromOwner = value; }
    [[nodiscard]] bool GetUseTemplateFromOwner() const noexcept { return useTemplateFromOwner; }
    void SetDestroyOwnerOnPickup(bool value) noexcept { destroyOwnerOnPickup = value; }
    [[nodiscard]] bool GetDestroyOwnerOnPickup() const noexcept { return destroyOwnerOnPickup; }
    /** When true, pickup applies at most once (until re-enabled). */
    void SetPickupOnce(bool value) noexcept { pickupOnce = value; }
    [[nodiscard]] bool GetPickupOnce() const noexcept { return pickupOnce; }
    void SetEnabled(bool value) noexcept { enabled = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

private:
    void GrantToVisitor(GameObject& owner, GameObject& visitor) noexcept;

    Utf8String weaponId{"pickup"};
    bool useTemplateFromOwner = true;
    bool destroyOwnerOnPickup = false;
    bool pickupOnce = true;
    bool consumed = false;
    bool enabled = true;
};

}  // namespace Spark