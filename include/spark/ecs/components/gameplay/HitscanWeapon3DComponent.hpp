#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/ecs/GameComponent.hpp"
#include "spark/math/Vector3.hpp"

namespace Spark {

class GameObject;
class GameWorld;
class IInput;
class PhysicsQueryWorld3D;
class Scene;

/** Magazine-based hitscan firearm (raycast damage). Pair with player input or AI drivers. */
class HitscanWeapon3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::HitscanWeapon3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void BindScene(Scene& sceneIn, PhysicsQueryWorld3D& queriesIn) noexcept;

    void ResetAmmoFromCapacity() noexcept;
    void RestoreAmmoState(int ammoInMagazine, int ammoInReserve) noexcept;

    void TickCooldowns(float deltaSeconds) noexcept;
    void TickReloadInput(IInput& input, float deltaSeconds) noexcept;

    [[nodiscard]] bool TryFire(
            GameWorld& world,
            GameObject* instigator,
            const Vector3& origin,
            const Vector3& direction,
            Utf8String& outHitLabel,
            Vector3* outImpactWorld = nullptr) noexcept;

    void GrantAmmo(int magazineDelta, int reserveDelta) noexcept;

    [[nodiscard]] int GetAmmoInMag() const noexcept { return ammoInMag; }
    [[nodiscard]] int GetAmmoReserve() const noexcept { return ammoReserve; }
    [[nodiscard]] bool IsReloading() const noexcept { return reloadTimer > 0.0F; }

    float damage = 34.0F;
    float maxRangeM = 120.0F;
    float fireCooldownSeconds = 0.12F;
    float reloadSeconds = 1.35F;
    int magCapacity = 24;
    int reserveCapacity = 96;

private:
    Scene* scene = nullptr;
    PhysicsQueryWorld3D* queries = nullptr;
    float fireCooldownRemaining = 0.0F;
    float reloadTimer = 0.0F;
    int ammoInMag = 24;
    int ammoReserve = 96;
};

}  // namespace Spark