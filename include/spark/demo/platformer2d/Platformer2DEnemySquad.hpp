#pragma once

#include "spark/core/Array.hpp"
#include "spark/demo/platformer2d/Platformer2DBulletPool.hpp"
#include "spark/demo/platformer2d/Platformer2DConfig.hpp"
#include "spark/demo/platformer2d/Platformer2DExplosionFx.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/rendering/SpriteComponent.hpp"
#include "spark/math/Vector4.hpp"
#include "spark/core/SharedPtr.hpp"
#include "spark/scene/core/EntityHandle.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/texture/Texture2D.hpp"

namespace Spark::Platformer2D {

/**
 * Owns patrolling shooter enemies. Separates AI/update from the demo shell so students can study one concern at a time.
 */
class EnemySquad final {
public:
    struct Enemy {
        bool alive = false;
        /** Prefer resolving via world; do not keep raw pointers across deferred destroy. */
        Spark::EntityHandle handle{};
        Spark::TransformComponent* tr = nullptr;
        Spark::SpriteComponent* spr = nullptr;
        float patrolMinX = 0.0F;
        float patrolMaxX = 0.0F;
        float patrolDir = 1.0F;
        float fireCooldown = 0.0F;
        float attackFlashTimer = 0.0F;
        float bobPhase = 0.0F;
        float baseY = 0.0F;

        [[nodiscard]] Spark::GameObject* TryResolve(Spark::GameWorld& world) const noexcept {
            return world.TryResolve(handle);
        }
    };

    void Load(
            Spark::GameWorld& world,
            const Spark::SharedPtr<Spark::Texture2D>& enemyAtlas,
            const Spark::Vector4& idleUv,
            const Spark::Vector4& attackUv);

    void SetSpriteUvs(const Spark::Vector4& idleUvIn, const Spark::Vector4& attackUvIn) noexcept;

    /** Spawns one patrol enemy (tilemap registry path). @return Enemy root object. */
    [[nodiscard]] Spark::GameObject* SpawnAt(
            Spark::GameWorld& world,
            const Spark::SharedPtr<Spark::Texture2D>& enemyAtlas,
            float worldX,
            float worldY,
            float patrolMinX,
            float patrolMaxX,
            int sortOrder);

    void Unload(Spark::GameWorld& world) noexcept;

    void Tick(
            float deltaSeconds,
            float sceneTime,
            float playerX,
            float playerY,
            BulletPool& enemyBullets,
            const BulletProfile& enemyBulletProfile) noexcept;

    /** Called when an enemy <c>HealthComponent</c> reaches zero (melee or other damage). */
    void OnEnemyDied(Spark::GameObject& enemy, ExplosionFx& explosions) noexcept;

    /** Flushes <c>GameWorld</c> pending destroys for enemies queued by <c>OnEnemyDied</c>. */
    void FlushPendingDestroys(Spark::GameWorld& world) noexcept;

    [[nodiscard]] int GetDefeatedCount() const noexcept { return defeatedCount; }
    [[nodiscard]] int GetTotalCount() const noexcept { return Config::kEnemyCount; }
    [[nodiscard]] Spark::Array<Enemy>& Enemies() noexcept { return enemies; }

private:
    [[nodiscard]] bool TrySpawnEnemyBullet(
            Enemy& enemy,
            float playerX,
            float playerY,
            BulletPool& enemyBullets,
            const BulletProfile& profile) noexcept;

    Spark::Array<Enemy> enemies{};
    Spark::Vector4 idleUv{};
    Spark::Vector4 attackUv{};
    int defeatedCount = 0;
};

}  // namespace Spark::Platformer2D
