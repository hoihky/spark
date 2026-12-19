#pragma once

#include "afire/demo/platformer2d/Platformer2DBulletPool.hpp"
#include "afire/demo/platformer2d/Platformer2DConfig.hpp"
#include "afire/ecs/components/animation/Sprite2DCharacterAnimFsmComponent.hpp"
#include "afire/ecs/components/gameplay/DamageableComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/audio/SoundClip.hpp"
#include "afire/core/SharedPtr.hpp"

namespace Afire {
class GameObject;
}

namespace Afire::Platformer2D {

/**
 * Facade for player weapon + damage reception. Keeps vitality rules in one place (invulnerability window, damage amounts).
 */
class PlayerCombat final {
public:
    void TickCooldown(float deltaSeconds, Afire::DamageableComponent* damageable = nullptr) noexcept;

    [[nodiscard]] bool CanTakeHit() const noexcept { return hurtCooldown <= 0.0F; }

    [[nodiscard]] bool TryFireOnAttackPressed(
            bool attackPressedThisFrame,
            float playerX,
            float playerY,
            bool facingLeft,
            Afire::GameObject* instigator,
            BulletPool& playerBullets,
            const BulletProfile& playerBulletProfile) noexcept;

    /** Presentation / cooldown after ECS projectile damage to the player hierarchy. */
    void OnPlayerDamagedByEnemyBullet(
            Afire::GameObject& hitObject,
            Afire::GameObject* playerRoot,
            float appliedDamage,
            Afire::Sprite2DCharacterAnimFsmComponent* animFsm,
            Afire::GameObject* audioActor,
            const Afire::SharedPtr<Afire::SoundClip>& hurtClip) noexcept;

    void ClearIncomingProjectiles(BulletPool& enemyBullets) noexcept;

private:
    float hurtCooldown = 0.0F;
};

}  // namespace Afire::Platformer2D
