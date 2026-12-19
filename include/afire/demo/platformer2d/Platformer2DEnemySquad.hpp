#pragma once

#include "afire/core/Array.hpp"
#include "afire/demo/platformer2d/Platformer2DBulletPool.hpp"
#include "afire/demo/platformer2d/Platformer2DConfig.hpp"
#include "afire/demo/platformer2d/Platformer2DExplosionFx.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/EntityHandle.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace Afire::Platformer2D {

/**
 * Owns patrolling shooter enemies. Separates AI/update from the demo shell so students can study one concern at a time.
 */
class EnemySquad final {
public:
    struct Enemy {
        bool alive = false;
        /** Prefer resolving via world; do not keep raw pointers across deferred destroy. */
        Afire::EntityHandle handle{};
        Afire::TransformComponent* tr = nullptr;
        Afire::SpriteComponent* spr = nullptr;
        float patrolMinX = 0.0F;
        float patrolMaxX = 0.0F;
        float patrolDir = 1.0F;
        float fireCooldown = 0.0F;
        float attackFlashTimer = 0.0F;
        float bobPhase = 0.0F;
        float baseY = 0.0F;

        [[nodiscard]] Afire::GameObject* TryResolve(Afire::GameWorld& world) const noexcept {
            return world.TryResolve(handle);
        }
    };

    void Load(
            Afire::GameWorld& world,
            const Afire::SharedPtr<Afire::Texture2D>& enemyAtlas,
            const Afire::Vector4& idleUv,
            const Afire::Vector4& attackUv);

    void SetSpriteUvs(const Afire::Vector4& idleUvIn, const Afire::Vector4& attackUvIn) noexcept;

    /** Spawns one patrol enemy (tilemap registry path). @return Enemy root object. */
    [[nodiscard]] Afire::GameObject* SpawnAt(
            Afire::GameWorld& world,
            const Afire::SharedPtr<Afire::Texture2D>& enemyAtlas,
            float worldX,
            float worldY,
            float patrolMinX,
            float patrolMaxX,
            int sortOrder);

    void Unload(Afire::GameWorld& world) noexcept;

    void Tick(
            float deltaSeconds,
            float sceneTime,
            float playerX,
            float playerY,
            BulletPool& enemyBullets,
            const BulletProfile& enemyBulletProfile) noexcept;

    /** Called when an enemy <c>HealthComponent</c> reaches zero (melee or other damage). */
    void OnEnemyDied(Afire::GameObject& enemy, ExplosionFx& explosions) noexcept;

    /** Flushes <c>GameWorld</c> pending destroys for enemies queued by <c>OnEnemyDied</c>. */
    void FlushPendingDestroys(Afire::GameWorld& world) noexcept;

    [[nodiscard]] int GetDefeatedCount() const noexcept { return defeatedCount; }
    [[nodiscard]] int GetTotalCount() const noexcept { return Config::kEnemyCount; }
    [[nodiscard]] Afire::Array<Enemy>& Enemies() noexcept { return enemies; }

private:
    [[nodiscard]] bool TrySpawnEnemyBullet(
            Enemy& enemy,
            float playerX,
            float playerY,
            BulletPool& enemyBullets,
            const BulletProfile& profile) noexcept;

    Afire::Array<Enemy> enemies{};
    Afire::Vector4 idleUv{};
    Afire::Vector4 attackUv{};
    int defeatedCount = 0;
};

}  // namespace Afire::Platformer2D
