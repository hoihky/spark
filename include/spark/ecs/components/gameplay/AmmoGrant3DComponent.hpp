#pragma once

#include "spark/ecs/GameComponent.hpp"

namespace Spark {

/**
 * Grants ammo to a <c>HitscanWeapon3DComponent</c> on the object that enters this entity's 3D trigger.
 * Requires sibling <c>TriggerVolume3DComponent</c> (physics emits <c>Physics3DTriggerEnter</c>).
 */
class AmmoGrant3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::AmmoGrant3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override;

    void SetMagazineAmmo(int value) noexcept { magazineAmmo = value > 0 ? value : 0; }
    [[nodiscard]] int GetMagazineAmmo() const noexcept { return magazineAmmo; }

    void SetReserveAmmo(int value) noexcept { reserveAmmo = value > 0 ? value : 0; }
    [[nodiscard]] int GetReserveAmmo() const noexcept { return reserveAmmo; }

    void SetDestroyOwnerOnGrant(bool value) noexcept { destroyOwnerOnGrant = value; }
    [[nodiscard]] bool GetDestroyOwnerOnGrant() const noexcept { return destroyOwnerOnGrant; }

    /** When true, ammo is granted at most once (until re-enabled). */
    void SetGrantOnce(bool value) noexcept { grantOnce = value; }
    [[nodiscard]] bool GetGrantOnce() const noexcept { return grantOnce; }

    void SetEnabled(bool value) noexcept { enabled = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

private:
    int magazineAmmo = 12;
    int reserveAmmo = 24;
    bool destroyOwnerOnGrant = false;
    bool grantOnce = true;
    bool consumed = false;
    bool enabled = true;
};

}  // namespace Spark