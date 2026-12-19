#include "afire/demo/platformer2d/Platformer2DEnemySquad.hpp"

#include "afire/demo/platformer2d/Platformer2DCombatMath.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/physics/2d/Hurtbox2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/physics/2d/CollisionFilter2D.hpp"

#include <algorithm>
#include <cmath>

namespace Afire::Platformer2D {

void EnemySquad::Load(
        Afire::GameWorld& world,
        const Afire::SharedPtr<Afire::Texture2D>& enemyAtlas,
        const Afire::Vector4& idleUvIn,
        const Afire::Vector4& attackUvIn)
{
    Unload(world);
    idleUv = idleUvIn;
    attackUv = attackUvIn;
    defeatedCount = 0;
    enemies.Clear();
    enemies.Resize(static_cast<std::size_t>(Config::kEnemyCount));
    for (int ei = 0; ei < Config::kEnemyCount; ++ei) {
        const float ex = Config::kEnemySpawns[static_cast<std::size_t>(ei)][0];
        const float ey = Config::kEnemySpawns[static_cast<std::size_t>(ei)][1];
        const float pMin = Config::kEnemySpawns[static_cast<std::size_t>(ei)][2];
        const float pMax = Config::kEnemySpawns[static_cast<std::size_t>(ei)][3];
        Afire::GameObject* ego = world.Entities().Create();
        ego->GetName() = Afire::Utf8String("PlatEnemy");
        Afire::TransformComponent* etr = ego->AddComponent<Afire::TransformComponent>();
        etr->SetTranslation({ex, ey, 0.045F + 0.0002F * static_cast<float>(ei)});
        etr->SetScale({Config::kEnemyDrawScale, Config::kEnemyDrawScale, 1.0F});
        Afire::SpriteComponent* espr = ego->AddComponent<Afire::SpriteComponent>(
                enemyAtlas,
                Afire::Vector4{1.0F, 1.0F, 1.0F, 1.0F},
                idleUv,
                710 + ei);
        auto* enemyHurtbox = ego->AddComponent<Afire::Hurtbox2DComponent>();
        enemyHurtbox->SetShape(Afire::Hurtbox2DShape::Circle);
        enemyHurtbox->SetRadius(0.68F);
        enemyHurtbox->SetCategoryBits(Config::kEnemyHurtboxCategoryBits);
        enemyHurtbox->SetMaskBits(Afire::CollisionFilter2D::AllLayersMask());
        ego->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Static, 0.0F);
        ego->AddComponent<Afire::HealthComponent>(1.0F);
        enemies[static_cast<std::size_t>(ei)] = {
                true,
                ego->GetHandle(),
                etr,
                espr,
                pMin,
                pMax,
                1.0F,
                0.85F + 0.4F * static_cast<float>(ei),
                0.0F,
                1.7F * static_cast<float>(ei),
                ey};
    }
}

void EnemySquad::SetSpriteUvs(const Afire::Vector4& idleUvIn, const Afire::Vector4& attackUvIn) noexcept {
    idleUv = idleUvIn;
    attackUv = attackUvIn;
}

Afire::GameObject* EnemySquad::SpawnAt(
        Afire::GameWorld& world,
        const Afire::SharedPtr<Afire::Texture2D>& enemyAtlas,
        const float worldX,
        const float worldY,
        const float patrolMinX,
        const float patrolMaxX,
        const int sortOrder)
{
    const std::size_t ei = enemies.GetSize();
    enemies.PushBack({});
    const float ey = worldY;
    Afire::GameObject* ego = world.Entities().Create();
    ego->GetName() = Afire::Utf8String("PlatEnemy");
    Afire::TransformComponent* etr = ego->AddComponent<Afire::TransformComponent>();
    etr->SetTranslation({worldX, ey, 0.045F + 0.0002F * static_cast<float>(ei)});
    etr->SetScale({Config::kEnemyDrawScale, Config::kEnemyDrawScale, 1.0F});
    Afire::SpriteComponent* espr = ego->AddComponent<Afire::SpriteComponent>(
            enemyAtlas,
            Afire::Vector4{1.0F, 1.0F, 1.0F, 1.0F},
            idleUv,
            sortOrder);
    auto* enemyHurtbox = ego->AddComponent<Afire::Hurtbox2DComponent>();
    enemyHurtbox->SetShape(Afire::Hurtbox2DShape::Circle);
    enemyHurtbox->SetRadius(0.68F);
    enemyHurtbox->SetCategoryBits(Config::kEnemyHurtboxCategoryBits);
    enemyHurtbox->SetMaskBits(Afire::CollisionFilter2D::AllLayersMask());
    ego->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Static, 0.0F);
    ego->AddComponent<Afire::HealthComponent>(1.0F);
    enemies[ei] = {
            true,
            ego->GetHandle(),
            etr,
            espr,
            patrolMinX,
            patrolMaxX,
            1.0F,
            0.85F + 0.4F * static_cast<float>(ei),
            0.0F,
            1.7F * static_cast<float>(ei),
            ey};
    return ego;
}

void EnemySquad::Unload(Afire::GameWorld& world) noexcept
{
    for (std::size_t ei = 0; ei < enemies.GetSize(); ++ei) {
        if (Afire::GameObject* go = enemies[ei].TryResolve(world)) {
            world.DestroyGameObject(go);
        }
    }
    enemies.Clear();
    defeatedCount = 0;
}

bool EnemySquad::TrySpawnEnemyBullet(
        Enemy& enemy,
        const float playerX,
        const float playerY,
        BulletPool& enemyBullets,
        const BulletProfile& profile) noexcept
{
    if (!enemy.alive || enemy.tr == nullptr) {
        return false;
    }
    const Afire::Vector3 epos = enemy.tr->GetLocalTransform().translation;
    float dx = playerX - epos.x;
    float dy = playerY - epos.y;
    float dirX = 0.0F;
    float dirY = 0.0F;
    CombatMath::NormalizeOrDefault(dx, dy, enemy.patrolDir, 0.0F, dirX, dirY);
    Afire::GameObject* owner = enemy.tr != nullptr ? enemy.tr->GetOwner() : nullptr;
    const bool spawned = enemyBullets.TrySpawn(
            epos.x + dirX * (Config::kEnemyHalfW * 0.95F),
            epos.y + dirY * (Config::kEnemyHalfW * 0.35F) + Config::kEnemyHalfH * 0.08F,
            dirX,
            dirY,
            owner,
            profile);
    if (spawned) {
        enemy.attackFlashTimer = 0.24F;
    }
    return spawned;
}

void EnemySquad::Tick(
        const float deltaSeconds,
        const float sceneTime,
        const float playerX,
        const float playerY,
        BulletPool& enemyBullets,
        const BulletProfile& enemyBulletProfile) noexcept
{
    for (std::size_t ei = 0; ei < enemies.GetSize(); ++ei) {
        Enemy& enemy = enemies[ei];
        if (!enemy.alive || enemy.tr == nullptr) {
            continue;
        }
        Afire::Vector3 pos = enemy.tr->GetLocalTransform().translation;
        pos.x += enemy.patrolDir * Config::kEnemyPatrolSpeed * deltaSeconds;
        if (pos.x <= enemy.patrolMinX) {
            pos.x = enemy.patrolMinX;
            enemy.patrolDir = 1.0F;
        } else if (pos.x >= enemy.patrolMaxX) {
            pos.x = enemy.patrolMaxX;
            enemy.patrolDir = -1.0F;
        }
        const float bob = std::sin(sceneTime * 3.2F + enemy.bobPhase) * Config::kEnemyBobAmplitude;
        pos.y = enemy.baseY + bob;
        enemy.tr->SetTranslation(pos);
        const float sx = enemy.patrolDir < 0.0F ? -Config::kEnemyDrawScale : Config::kEnemyDrawScale;
        enemy.tr->SetScale({sx, Config::kEnemyDrawScale, 1.0F});

        if (enemy.spr != nullptr) {
            if (enemy.attackFlashTimer > 0.0F) {
                enemy.attackFlashTimer = std::max(0.0F, enemy.attackFlashTimer - deltaSeconds);
                enemy.spr->SetUvRect(attackUv);
            } else {
                enemy.spr->SetUvRect(idleUv);
            }
        }

        enemy.fireCooldown -= deltaSeconds;
        if (enemy.fireCooldown > 0.0F) {
            continue;
        }
        const float dx = playerX - pos.x;
        const float dy = playerY - pos.y;
        if (std::fabs(dx) > Config::kEnemyShootRangeX || std::fabs(dy) > Config::kEnemyShootRangeY) {
            continue;
        }
        const bool playerAhead =
                (enemy.patrolDir > 0.0F && dx > 0.75F) || (enemy.patrolDir < 0.0F && dx < -0.75F);
        if (!playerAhead) {
            continue;
        }
        if (TrySpawnEnemyBullet(enemy, playerX, playerY, enemyBullets, enemyBulletProfile)) {
            enemy.fireCooldown = 2.35F + 0.45F * static_cast<float>(ei % 3U);
        } else {
            enemy.fireCooldown = 0.45F;
        }
    }
}

void EnemySquad::OnEnemyDied(Afire::GameObject& enemy, ExplosionFx& explosions) noexcept {
    const Afire::EntityHandle deadHandle = enemy.GetHandle();
    for (std::size_t ei = 0; ei < enemies.GetSize(); ++ei) {
        Enemy& slot = enemies[ei];
        if (!slot.alive || slot.handle != deadHandle) {
            continue;
        }
        const Afire::Vector3 epos = slot.tr != nullptr ? slot.tr->GetLocalTransform().translation : Afire::Vector3::Zero;
        explosions.SpawnMeleeDefeat(epos.x, epos.y);
        slot.alive = false;
        enemy.GetWorld().DestroyGameObjectAtEndOfFrame(&enemy);
        slot.handle = Afire::EntityHandle::Null();
        slot.tr = nullptr;
        slot.spr = nullptr;
        ++defeatedCount;
        return;
    }
}

void EnemySquad::FlushPendingDestroys(Afire::GameWorld& world) noexcept {
    world.FlushPendingDestroyGameObjects();
}

}  // namespace Afire::Platformer2D
