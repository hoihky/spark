#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/core/Utility.hpp"
#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/DemoFoundation.hpp"
#include "afire/demo/DemoProceduralSound.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/demo/platformer2d/Platformer2DBulletPool.hpp"
#include "afire/demo/platformer2d/Platformer2DConfig.hpp"
#include "afire/demo/platformer2d/Platformer2DEnemySquad.hpp"
#include "afire/demo/platformer2d/Platformer2DExplosionFx.hpp"
#include "afire/gameplay/gameflow/GameFlowCoordinator.hpp"
#include "afire/gameplay/gameflow/GameFlowPersistentData.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/core/load/SceneLoadSession.hpp"
#include "afire/scene/core/load/SceneManager.hpp"
#include "afire/demo/platformer2d/Platformer2DHealthHud.hpp"
#include "afire/demo/platformer2d/Platformer2DPlayerCombat.hpp"
#include "afire/ecs/components/camera/Camera2DRigComponent.hpp"
#include "afire/ecs/components/camera/ScreenShakeComponent.hpp"
#include "afire/ecs/components/animation/AnimationHitbox2DComponent.hpp"
#include "afire/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "afire/ecs/components/animation/Sprite2DCharacterAnimFsmComponent.hpp"
#include "afire/ecs/components/gameplay/GameStateComponent.hpp"
#include "afire/ecs/components/input/PlayerInputComponent.hpp"
#include "afire/ecs/components/physics/2d/CharacterController2DComponent.hpp"
#include "afire/ecs/components/rendering/SpriteLighting2DComponent.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/audio/SoundClip.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"

#include <cmath>

namespace Afire {

/**
 * Teaching-oriented 2D platformer shell. Gameplay is split into small subsystems under
 * <c>afire/demo/platformer2d/</c> (object pools, squad AI, HUD observer, player combat facade).
 *
 * **Canonical 2D frame pipeline** (paired with <c>GltfSamples3DDemo</c> for 3D) — programming guide Part 1, <c>04-engine-loop.md</c>.
 *
 * Patterns demonstrated:
 * - **Facade** — this class wires subsystems without embedding every detail.
 * - **Object pool** — <c>Platformer2D::BulletPool</c>; defeat bursts via <c>VfxSubsystem</c> (<c>ExplosionFx</c> facade).
 * - **Strategy** — <c>Platformer2D::BulletProfile</c> for player vs enemy shots.
 * - **Observer / presentation** — <c>Platformer2D::HealthHud</c> mirrors <c>HealthComponent</c>.
 */
class Platformer2DSpawnHost;

class Platformer2DDemo {
    friend class Platformer2DSpawnHost;

public:
    static constexpr int kPlatformCount = 16;
    static constexpr float kPlayerHalfW = Platformer2D::Config::kPlayerHalfW;
    static constexpr float kPlayerHalfH = Platformer2D::Config::kPlayerHalfH;
    static constexpr float kGroundSurfaceY = 0.0F;
    static constexpr std::uint32_t kPlatformTileNumbers[kPlatformCount] = {
            1U,  1U,  2U,  3U,  20U, 40U, 2U,  3U,  1U,  4U,  20U, 40U, 3U,  20U, 1U,  2U,
    };
    static constexpr float kPlatforms[kPlatformCount][4] = {
            {-12.0F, -3.25F, 54.0F, 0.0F},
            {-7.25F, 0.2F, -0.2F, 0.95F},
            {0.05F, 0.9F, 4.35F, 1.52F},
            {5.65F, 1.95F, 9.15F, 2.42F},
            {10.35F, 2.85F, 14.85F, 3.38F},
            {16.1F, 3.82F, 20.9F, 4.32F},
            {22.35F, 4.68F, 27.85F, 5.22F},
            {30.2F, 5.82F, 36.25F, 6.38F},
            {38.8F, 6.92F, 48.5F, 7.55F},
            {17.85F, 0.52F, 24.15F, 1.08F},
            {26.4F, 0.82F, 32.1F, 1.38F},
            {7.85F, 0.18F, 11.15F, 0.62F},
            {-11.0F, 0.0F, -9.2F, 1.75F},
            {33.85F, 3.15F, 38.65F, 3.68F},
            {41.5F, 3.95F, 48.25F, 4.48F},
            {13.85F, 5.05F, 17.65F, 5.55F},
    };
    static constexpr int kGemCount = 16;
    static constexpr float kGemSpawns[kGemCount][2] = {
            {-5.2F, 1.25F},
            {2.35F, 1.95F},
            {7.4F, 2.85F},
            {12.6F, 3.75F},
            {18.5F, 4.75F},
            {25.1F, 5.65F},
            {33.2F, 6.85F},
            {43.3F, 8.05F},
            {21.0F, 1.55F},
            {29.25F, 1.65F},
            {9.5F, 0.95F},
            {36.2F, 4.25F},
            {-6.5F, 2.15F},
            {35.25F, 4.05F},
            {15.75F, 6.05F},
            {45.0F, 5.35F},
    };
    static constexpr float kFallRespawnY = -8.0F;
    static constexpr float kGemDrawScale = 0.72F;
    static constexpr float kGoalCenterX = Platformer2D::Config::kGoalCenterX;
    static constexpr float kGoalCenterY = Platformer2D::Config::kGoalCenterY;
    static constexpr float kGoalHalfW = Platformer2D::Config::kGoalHalfW;
    static constexpr float kGoalHalfH = Platformer2D::Config::kGoalHalfH;
    static constexpr std::uint16_t kGemHurtboxCategoryBits = Platformer2D::Config::kGemHurtboxCategoryBits;

    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);
    void Unload(Afire::GameWorld& w);
    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world);
    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);

private:
    [[nodiscard]] Platformer2D::BulletProfile MakePlayerBulletProfile() const noexcept;
    [[nodiscard]] Platformer2D::BulletProfile MakeEnemyBulletProfile() const noexcept;
    void SpawnBackgroundLayers(Afire::GameWorld& world);
    void WireParallaxLayers() noexcept;
    void UpdateGoalPresentation(float deltaSeconds) noexcept;
    void RefreshStatusHud() noexcept;
    void RespawnPlayerAtSpawn() noexcept;

    DemoRootCollection roots{};
    Afire::Array<Afire::GameObject*> gemObjects{};
    Afire::Array<Afire::Vector2> gemBasePositions{};
    Afire::SharedPtr<Afire::Texture2D> gemTex{};
    Afire::SharedPtr<Afire::Texture2D> platformTilesTex{};
    Afire::SharedPtr<Afire::Texture2D> playerAtlasTex{};
    Afire::SharedPtr<Afire::Texture2D> playerNormalTex{};
    Afire::SharedPtr<Afire::Texture2D> enemyAtlasTex{};
    Afire::SharedPtr<Afire::Texture2D> playerBulletTex{};
    Afire::SharedPtr<Afire::Texture2D> enemyBulletTex{};
    Afire::SharedPtr<Afire::Texture2D> hudWhiteTex{};
    Afire::SharedPtr<Afire::Texture2D> bgSkyTex{};
    Afire::SharedPtr<Afire::Texture2D> bgHillsTex{};
    Afire::SharedPtr<Afire::Texture2D> bgMountainsTex{};
    Afire::SharedPtr<Afire::Texture2D> bgCloudTex{};
    Afire::SharedPtr<Afire::Texture2D> goalFlagTex{};
    bool platformUsingKenneyTilesheet = false;
    std::uint32_t playerAtlasColumns = 5U;
    std::uint32_t enemyAtlasColumns = 1U;
    Afire::Vector4 enemyIdleUv{0.0F, 0.0F, 1.0F, 1.0F};
    Afire::Vector4 enemyAttackUv{0.0F, 0.0F, 1.0F, 1.0F};

    Afire::GameObject* mainCameraGo = nullptr;
    Afire::Camera2DRigComponent* cameraRig = nullptr;
    Afire::ScreenShakeComponent* cameraShake = nullptr;
    Afire::GameObject* gameFlowGo = nullptr;
    Afire::GameStateComponent* gameState = nullptr;
    Afire::GameObject* playerObject = nullptr;
    Afire::TransformComponent* playerTr = nullptr;
    Afire::Rigidbody2DComponent* playerRb = nullptr;
    Afire::CharacterController2DComponent* playerController = nullptr;
    Afire::AnimationHitbox2DComponent* playerMelee = nullptr;
    Afire::HealthComponent* playerHealth = nullptr;
    Afire::DamageableComponent* playerDamageable = nullptr;
    SpriteAnimatorComponent* playerAnim = nullptr;
    Sprite2DCharacterAnimFsmComponent* playerCharFsm = nullptr;
    Afire::PlayerInputComponent* playerInput = nullptr;
    float playerBaseScaleX = kPlayerHalfW * 2.0F;
    float playerBaseScaleY = kPlayerHalfH * 2.0F;
    Afire::Vector3 playerSpawnPosition{
            Platformer2D::Config::kPlayerSpawnX,
            kGroundSurfaceY + kPlayerHalfH,
            0.04F};
    bool facingLeft = false;

    Afire::SharedPtr<Afire::SoundClip> sfxJump{};
    Afire::SharedPtr<Afire::SoundClip> sfxCoin{};
    Afire::SharedPtr<Afire::SoundClip> sfxExplosion{};
    Afire::SharedPtr<Afire::SoundClip> sfxHurt{};
    Afire::SharedPtr<Afire::SoundClip> sfxPowerUp{};

    Afire::GameObject* bgSkyGo = nullptr;
    Afire::TransformComponent* bgSkyTr = nullptr;
    Afire::GameObject* bgMountainsGo = nullptr;
    Afire::TransformComponent* bgMountainsTr = nullptr;
    Afire::GameObject* bgHillsGo = nullptr;
    Afire::TransformComponent* bgHillsTr = nullptr;
    Afire::GameObject* bgCloudGoA = nullptr;
    Afire::TransformComponent* bgCloudTrA = nullptr;
    Afire::GameObject* bgCloudGoB = nullptr;
    Afire::TransformComponent* bgCloudTrB = nullptr;
    Afire::GameObject* goalFlagGo = nullptr;
    Afire::TransformComponent* goalFlagTr = nullptr;
    Afire::GameObject* goalGlowGo = nullptr;
    Afire::TransformComponent* goalGlowTr = nullptr;
    Afire::GameObject* goalTriggerGo = nullptr;

    Afire::SoundEngine* audioEngine = nullptr;
    Afire::IEngineContext* engineContext = nullptr;

    Platformer2D::BulletPool playerBullets{};
    Platformer2D::BulletPool enemyBullets{};
    Platformer2D::ExplosionFx explosions{};
    Platformer2D::HealthHud healthHud{};
    Platformer2D::EnemySquad enemySquad{};
    Platformer2D::PlayerCombat playerCombat{};

    DemoHelpHud helpHud{};
    PhysicsSubsystem physics{};

    int gemsCollected = 0;
    int gemsTotal = 0;
    float sceneTime = 0.0F;
    float goalPulse = 0.0F;
    char statusHudBuffer[160]{};

    Afire::UniquePtr<Afire::SceneManager> sceneManager{};
    Afire::UniquePtr<Afire::SceneLoadSession> levelLoadSession{};
    Afire::SceneInstanceId levelSceneId = Afire::kInvalidSceneInstanceId;
    Afire::GameObject* levelRoot = nullptr;
    bool authoredLevelActive = false;
    Utf8String levelLoadError{};

    GameFlowCoordinator gameFlow{};
    GameFlowPersistentData persistentData{};
};

}  // namespace Afire
