#pragma once

#include "afire/core/Utility.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/DemoProceduralSound.hpp"
#include "afire/demo/platformer2d/Platformer2DBulletPool.hpp"
#include "afire/demo/platformer2d/Platformer2DExplosionFx.hpp"
#include "afire/demo/platformer2d/Platformer2DHealthHud.hpp"
#include "afire/ecs/components/camera/Camera2DComponent.hpp"
#include "afire/audio/SoundClip.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/audio/SoundFileLoader.hpp"
#include "afire/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "afire/ecs/components/gameplay/DamageableComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/physics/2d/HingeJoint2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/physics/2d/colliders/Collider2D.hpp"
#include "afire/physics/2d/colliders/ColliderBakePipeline2D.hpp"
#include "afire/physics/2d/Collision2D.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/physics/2d/SpatialHashGrid2D.hpp"
#include "afire/render/sprites2d/SpriteLighting2D.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <format>

namespace Afire {

/**
 * Procedural maze + spatial-hash physics, gem collectibles, and ghost enemies with basic chase AI.
 * Sprites use Kenney *Tiny Dungeon* when present under `assets/sprites/kenney_tiny-dungeon/`.
 */
class BroadPhase2DDemo {
public:
    static constexpr int kMazeLogicalW = 17;
    static constexpr int kMazeLogicalH = 13;
    static constexpr int kCorridorFloorCells = 3;
    static constexpr int kMazeStride = kCorridorFloorCells + 1;
    static constexpr int kMazeW = kMazeLogicalW * kMazeStride - 1;
    static constexpr int kMazeH = kMazeLogicalH * kMazeStride - 1;
    static constexpr float kCellWorld = 5.0F;
    static constexpr float kCameraHalfExtentInCells = 3.4F;

    static constexpr int kEnemyCount = 12;
    static constexpr float kPlayerMaxHealth = 100.0F;
    static constexpr float kEnemyBulletDamage = 8.0F;
    static constexpr float kPlayerHurtCooldownSeconds = 0.58F;
    static constexpr float kPlayerHalfW = 0.34F * kCellWorld;
    static constexpr float kPlayerHalfH = 0.34F * kCellWorld;
    static constexpr float kEnemyHalfW = 0.30F * kCellWorld;
    static constexpr float kEnemyHalfH = 0.30F * kCellWorld;

    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);
    void Unload(Afire::GameWorld& w);
    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world);
    void Render(Afire::Scene& /*scene*/, Afire::GameWorld& world, Afire::IEngineContext& context);

private:
    struct MazeEnemy {
        bool alive = false;
        Afire::GameObject* go = nullptr;
        Afire::TransformComponent* tr = nullptr;
        Afire::Rigidbody2DComponent* rb = nullptr;
        Afire::Vector2 homePos{};
        float shootCooldown = 0.0F;
        float wanderPhase = 0.0F;
        std::uint32_t spriteTile = 0U;
    };

    [[nodiscard]] Platformer2D::BulletProfile MakePlayerBulletProfile() const noexcept;
    [[nodiscard]] Platformer2D::BulletProfile MakeEnemyBulletProfile() const noexcept;
    void SpawnEnemies(Afire::GameWorld& world, const Afire::Array<Afire::Vector2>& spawnPoints);
    void TickEnemies(float deltaSeconds, float playerX, float playerY);

    Afire::Array<Afire::GameObject*> roots{};
    Afire::Array<Afire::GameObject*> gemObjects{};
    Afire::Array<Afire::Vector2> gemBasePositions{};
    Afire::Array<MazeEnemy> enemies{};
    Afire::Camera2D camera{};
    Afire::SharedPtr<Afire::Texture2D> dungeonAtlasTex{};
    Afire::SharedPtr<Afire::Texture2D> bulletTex{};
    Afire::SharedPtr<Afire::Texture2D> enemyBulletTex{};
    Afire::SharedPtr<Afire::Texture2D> hudWhiteTex{};
    Afire::Array<Afire::SharedPtr<Afire::Texture2D>> enemySpriteTextures{};
    Array<Collider2D> staticColliders{};
    SpatialHashGrid2D broadGrid{};
    Array<std::uint32_t> queryScratch{};
    int wallCount = 0;
    Afire::GameObject* playerGo = nullptr;
    Afire::TransformComponent* playerTr = nullptr;
    Afire::Rigidbody2DComponent* playerRb = nullptr;
    Afire::HealthComponent* playerHealth = nullptr;
    Afire::DamageableComponent* playerDamageable = nullptr;
    Afire::GameObject* mainCameraGo = nullptr;
    Afire::Camera2DComponent* cameraComp = nullptr;
    Afire::GameObject* fpsHudObject = nullptr;
    Afire::TextOverlayComponent* fpsText = nullptr;
    Platformer2D::HealthHud healthHud{};
    float sceneTime = 0.0F;
    float playerHurtCooldown = 0.0F;
    float aimX = 1.0F;
    float aimY = 0.0F;
    float mazeOriginX = 0.0F;
    float mazeOriginY = 0.0F;
    int gemsCollected = 0;
    int gemsTotal = 0;
    int enemiesDefeated = 0;
    std::uint32_t lastBroadCandidates = 0;
    std::uint32_t lastNarrowHits = 0;
    PhysicsSubsystem physics{};
    Platformer2D::BulletPool playerBullets{};
    Platformer2D::BulletPool enemyBullets{};
    Platformer2D::ExplosionFx explosions{};
    Afire::SoundEngine* mazeAudioEngine = nullptr;
    Afire::SharedPtr<Afire::SoundClip> sfxCoin{};
    Afire::SharedPtr<Afire::SoundClip> sfxHurt{};
    Afire::SharedPtr<Afire::SoundClip> sfxExplosion{};
};

}  // namespace Afire
