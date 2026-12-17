#include "spark/demo/Platformer2DDemo.hpp"
#include "spark/scene/core/world/WorldSimulation.hpp"
#include "spark/demo/Platformer2DDemo_detail.hpp"
#include "spark/demo/DemoFoundation.hpp"
#include "spark/gameplay/save/GameSave.hpp"
#include "spark/audio/SoundFileLoader.hpp"
#include "spark/audio/SoundEngine.hpp"
#include "spark/ecs/components/animation/AnimationHitbox2DComponent.hpp"
#include "spark/ecs/components/gameplay/DamageableComponent.hpp"
#include "spark/ecs/components/gameplay/HealthComponent.hpp"
#include "spark/ecs/components/gameplay/PickupComponent.hpp"
#include "spark/ecs/components/physics/2d/CharacterController2DComponent.hpp"
#include "spark/ecs/components/camera/CameraBounds2DComponent.hpp"
#include "spark/ecs/components/gameplay/DamageZone2DComponent.hpp"
#include "spark/ecs/components/physics/2d/Hurtbox2DComponent.hpp"
#include "spark/ecs/components/world/SpawnPoint2DComponent.hpp"
#include "spark/scene/core/spawn/SceneSpawn2D.hpp"
#include "spark/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "spark/physics/2d/CollisionFilter2D.hpp"
#include "spark/ecs/components/physics/2d/OneWayPlatform2DComponent.hpp"
#include "spark/ecs/components/physics/2d/PhysicsMaterial2DComponent.hpp"
#include "spark/ecs/components/physics/2d/TriggerVolume2DComponent.hpp"
#include "spark/ecs/components/rendering/ParallaxLayerComponent.hpp"
#include "spark/ecs/components/camera/ScreenShakeComponent.hpp"
#include "spark/ecs/components/gameplay/GameFlowTriggerComponent.hpp"
#include "spark/ecs/components/gameplay/GameStateComponent.hpp"
#include "spark/ecs/components/input/InputActionMapComponent.hpp"
#include "spark/ecs/components/input/PlayerInputComponent.hpp"
#include "spark/ecs/components/audio/SoundCueComponent.hpp"
#include "spark/audio/ProceduralSoundPresets.hpp"
#include "spark/ecs/components/lighting/PointLight2DComponent.hpp"
#include "spark/ecs/components/rendering/SpriteLighting2DComponent.hpp"
#include "spark/ecs/components/camera/Camera2DComponent.hpp"
#include "spark/ecs/components/camera/Camera2DRigComponent.hpp"
#include "spark/ecs/components/rendering/BlendModeComponent.hpp"
#include "spark/render/scene/SceneBlendMode.hpp"
#include <cstdio>

namespace Spark {

namespace {

constexpr std::uint32_t kPlayerAtlasRows = 1U;
constexpr float kBackgroundAnchorX = 20.0F;

Spark::SharedPtr<Spark::Texture2D> MakeSkyGradientTexture()
{
    constexpr std::uint32_t kW = 4U;
    constexpr std::uint32_t kH = 128U;
    Spark::Texture2D tex(Spark::Utf8String("PlatBgSky"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    for (std::uint32_t y = 0; y < kH; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(kH - 1U);
        const Spark::Vector3 top{0.10F, 0.16F, 0.42F};
        const Spark::Vector3 horizon{0.98F, 0.58F, 0.34F};
        const Spark::Vector3 rgb{
                top.x + (horizon.x - top.x) * std::pow(t, 1.35F),
                top.y + (horizon.y - top.y) * std::pow(t, 1.35F),
                top.z + (horizon.z - top.z) * std::pow(t, 1.35F)};
        for (std::uint32_t x = 0; x < kW; ++x) {
            const std::size_t i = (static_cast<std::size_t>(y) * kW + x) * 4U;
            px[i] = static_cast<std::uint8_t>(std::clamp(rgb.x * 255.0F, 0.0F, 255.0F));
            px[i + 1U] = static_cast<std::uint8_t>(std::clamp(rgb.y * 255.0F, 0.0F, 255.0F));
            px[i + 2U] = static_cast<std::uint8_t>(std::clamp(rgb.z * 255.0F, 0.0F, 255.0F));
            px[i + 3U] = 255;
        }
    }
    tex.SetPixels(kW, kH, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::Texture2D> MakeHillSilhouetteTexture(const bool farLayer)
{
    constexpr std::uint32_t kW = 256U;
    constexpr std::uint32_t kH = 64U;
    Spark::Texture2D tex(Spark::Utf8String(farLayer ? "PlatBgMountains" : "PlatBgHills"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    const Spark::Vector3 hillRgb = farLayer ? Spark::Vector3{0.18F, 0.22F, 0.34F} : Spark::Vector3{0.12F, 0.34F, 0.28F};
    for (std::uint32_t y = 0; y < kH; ++y) {
        for (std::uint32_t x = 0; x < kW; ++x) {
            const float nx = static_cast<float>(x) / static_cast<float>(kW);
            const float waveA = std::sin(nx * 6.283F * (farLayer ? 1.4F : 2.2F)) * (farLayer ? 0.10F : 0.14F);
            const float waveB = std::sin(nx * 6.283F * (farLayer ? 3.1F : 4.8F) + 1.2F) * (farLayer ? 0.05F : 0.08F);
            const float crest = (farLayer ? 0.42F : 0.28F) + waveA + waveB;
            const float ny = static_cast<float>(y) / static_cast<float>(kH);
            const bool inside = ny <= crest;
            const std::size_t i = (static_cast<std::size_t>(y) * kW + x) * 4U;
            px[i] = static_cast<std::uint8_t>(hillRgb.x * 255.0F);
            px[i + 1U] = static_cast<std::uint8_t>(hillRgb.y * 255.0F);
            px[i + 2U] = static_cast<std::uint8_t>(hillRgb.z * 255.0F);
            px[i + 3U] = inside ? 255 : 0;
        }
    }
    tex.SetPixels(kW, kH, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::Texture2D> MakeCloudTexture()
{
    constexpr std::uint32_t kN = 48U;
    Spark::Texture2D tex(Spark::Utf8String("PlatBgCloud"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kN) * static_cast<std::size_t>(kN) * 4U);
    for (std::uint32_t y = 0; y < kN; ++y) {
        for (std::uint32_t x = 0; x < kN; ++x) {
            const float fx = (static_cast<float>(x) + 0.5F) / static_cast<float>(kN) - 0.5F;
            const float fy = (static_cast<float>(y) + 0.5F) / static_cast<float>(kN) - 0.5F;
            const float d = std::sqrt(fx * fx * 1.8F + fy * fy);
            const float alpha = std::clamp(1.0F - d * 2.2F, 0.0F, 1.0F);
            const std::size_t i = (static_cast<std::size_t>(y) * kN + x) * 4U;
            px[i] = 255;
            px[i + 1U] = 255;
            px[i + 2U] = 255;
            px[i + 3U] = static_cast<std::uint8_t>(alpha * alpha * 190.0F);
        }
    }
    tex.SetPixels(kN, kN, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::Texture2D> MakeGoalFlagTexture()
{
    constexpr std::uint32_t kW = 24U;
    constexpr std::uint32_t kH = 40U;
    Spark::Texture2D tex(Spark::Utf8String("PlatGoalFlag"));
    Spark::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    for (std::uint32_t y = 0; y < kH; ++y) {
        for (std::uint32_t x = 0; x < kW; ++x) {
            const float nx = static_cast<float>(x) / static_cast<float>(kW);
            const float ny = static_cast<float>(y) / static_cast<float>(kH);
            bool inside = false;
            Spark::Vector3 rgb{0.0F, 0.0F, 0.0F};
            if (nx < 0.12F && ny > 0.05F) {
                inside = true;
                rgb = {0.42F, 0.30F, 0.18F};
            } else if (nx >= 0.12F && ny > 0.55F) {
                const int stripe = static_cast<int>((nx - 0.12F) * 14.0F) % 2;
                inside = true;
                rgb = stripe == 0 ? Spark::Vector3{0.95F, 0.18F, 0.22F} : Spark::Vector3{0.98F, 0.96F, 0.92F};
            } else if (nx >= 0.12F && ny > 0.38F) {
                inside = true;
                rgb = {0.95F, 0.82F, 0.18F};
            }
            const std::size_t i = (static_cast<std::size_t>(y) * kW + x) * 4U;
            px[i] = static_cast<std::uint8_t>(rgb.x * 255.0F);
            px[i + 1U] = static_cast<std::uint8_t>(rgb.y * 255.0F);
            px[i + 2U] = static_cast<std::uint8_t>(rgb.z * 255.0F);
            px[i + 3U] = inside ? 255 : 0;
        }
    }
    tex.SetPixels(kW, kH, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::Texture2D> MakeHudWhitePixelTexture()
{
    Spark::Texture2D tex(Spark::Utf8String("PlatHudWhitePixel"));
    Spark::Array<std::uint8_t> px;
    px.Resize(4U);
    px[0] = 255;
    px[1] = 255;
    px[2] = 255;
    px[3] = 255;
    tex.SetPixels(1U, 1U, Spark::MoveTemp(px));
    return Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(tex));
}

Spark::SharedPtr<Spark::SoundClip> LoadPlatformerSfx(const char* bundledAssetPath)
{
    return TryLoadSoundClipFromBundledAsset(bundledAssetPath);
}

Spark::SharedPtr<Spark::SoundClip> LoadPlatformerBgm()
{
    Spark::SharedPtr<Spark::SoundClip> clip =
            TryLoadSoundClipFromBundledAsset("assets/audio/time_for_adventure.wav");
    if (!clip) {
        clip = TryLoadSoundClipFromBundledAsset("assets/audio/time_for_adventure.mp3");
    }
    return clip;
}

}  // namespace

Platformer2D::BulletProfile Platformer2DDemo::MakePlayerBulletProfile() const noexcept
{
    Platformer2D::BulletProfile profile{};
    profile.speed = Platformer2D::Config::kPlayerBulletSpeed;
    profile.halfW = Platformer2D::Config::kPlayerBulletHalfW;
    profile.halfH = Platformer2D::Config::kPlayerBulletHalfH;
    profile.drawScale = Platformer2D::Config::kPlayerBulletDrawScale;
    profile.lifetime = Platformer2D::Config::kBulletLifetimeSeconds;
    profile.damage = 1.0F;
    profile.baseTint = {0.35F, 0.88F, 1.0F, 0.94F};
    profile.additiveBlend = true;
    profile.blockOnSolidHit = true;
    profile.targetFilter.queryCategoryBits = Platformer2D::Config::kWeaponQueryCategoryBits;
    profile.targetFilter.queryMaskBits = Platformer2D::Config::kEnemyHurtboxCategoryBits;
    profile.targetFilter.hitSolids = false;
    profile.targetFilter.hitTriggers = true;
    return profile;
}

Platformer2D::BulletProfile Platformer2DDemo::MakeEnemyBulletProfile() const noexcept
{
    Platformer2D::BulletProfile profile{};
    profile.speed = Platformer2D::Config::kEnemyBulletSpeed;
    profile.halfW = Platformer2D::Config::kEnemyBulletHalfW;
    profile.halfH = Platformer2D::Config::kEnemyBulletHalfH;
    profile.drawScale = Platformer2D::Config::kEnemyBulletDrawScale;
    profile.lifetime = Platformer2D::Config::kBulletLifetimeSeconds;
    profile.damage = Platformer2D::Config::kEnemyBulletDamage;
    profile.baseTint = {1.0F, 0.62F, 0.28F, 0.90F};
    profile.additiveBlend = true;
    profile.blockOnSolidHit = true;
    profile.targetFilter.queryCategoryBits = Platformer2D::Config::kEnemyBulletQueryCategoryBits;
    profile.targetFilter.queryMaskBits = Platformer2D::Config::kPlayerHurtboxCategoryBits;
    profile.targetFilter.hitSolids = false;
    profile.targetFilter.hitTriggers = true;
    return profile;
}

void Platformer2DDemo::SpawnBackgroundLayers(Spark::GameWorld& world)
{
    bgSkyTex = MakeSkyGradientTexture();
    bgMountainsTex = MakeHillSilhouetteTexture(true);
    bgHillsTex = MakeHillSilhouetteTexture(false);
    bgCloudTex = MakeCloudTexture();
    goalFlagTex = MakeGoalFlagTexture();
    world.Assets().RegisterTexture(bgSkyTex, "spark/plat/bg_sky");
    world.Assets().RegisterTexture(bgMountainsTex, "spark/plat/bg_mountains");
    world.Assets().RegisterTexture(bgHillsTex, "spark/plat/bg_hills");
    world.Assets().RegisterTexture(bgCloudTex, "spark/plat/bg_cloud");
    world.Assets().RegisterTexture(goalFlagTex, "spark/plat/goal_flag");

    bgSkyGo = world.Entities().Create();
    bgSkyGo->GetName() = Spark::Utf8String("PlatBgSky");
    bgSkyTr = bgSkyGo->AddComponent<Spark::TransformComponent>();
    bgSkyTr->SetTranslation({kBackgroundAnchorX, 4.2F, -0.45F});
    bgSkyTr->SetScale({120.0F, 22.0F, 1.0F});
    bgSkyGo->AddComponent<Spark::SpriteComponent>(
            bgSkyTex, Spark::Vector4{1.0F, 1.0F, 1.0F, 1.0F}, Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 1);
    {
        auto* parallax = bgSkyGo->AddComponent<Spark::ParallaxLayerComponent>();
        parallax->SetFactorX(0.04F);
    }
    roots.Track(bgSkyGo);

    bgMountainsGo = world.Entities().Create();
    bgMountainsGo->GetName() = Spark::Utf8String("PlatBgMountains");
    bgMountainsTr = bgMountainsGo->AddComponent<Spark::TransformComponent>();
    bgMountainsTr->SetTranslation({kBackgroundAnchorX, 1.35F, -0.35F});
    bgMountainsTr->SetScale({92.0F, 10.5F, 1.0F});
    bgMountainsGo->AddComponent<Spark::SpriteComponent>(
            bgMountainsTex,
            Spark::Vector4{0.88F, 0.90F, 0.98F, 0.92F},
            Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            2);
    {
        auto* parallax = bgMountainsGo->AddComponent<Spark::ParallaxLayerComponent>();
        parallax->SetFactorX(0.18F);
    }
    roots.Track(bgMountainsGo);

    bgHillsGo = world.Entities().Create();
    bgHillsGo->GetName() = Spark::Utf8String("PlatBgHills");
    bgHillsTr = bgHillsGo->AddComponent<Spark::TransformComponent>();
    bgHillsTr->SetTranslation({kBackgroundAnchorX, 0.55F, -0.25F});
    bgHillsTr->SetScale({88.0F, 8.5F, 1.0F});
    bgHillsGo->AddComponent<Spark::SpriteComponent>(
            bgHillsTex,
            Spark::Vector4{0.72F, 0.95F, 0.78F, 0.95F},
            Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            3);
    {
        auto* parallax = bgHillsGo->AddComponent<Spark::ParallaxLayerComponent>();
        parallax->SetFactorX(0.32F);
    }
    roots.Track(bgHillsGo);

    bgCloudGoA = world.Entities().Create();
    bgCloudGoA->GetName() = Spark::Utf8String("PlatBgCloudA");
    bgCloudTrA = bgCloudGoA->AddComponent<Spark::TransformComponent>();
    bgCloudTrA->SetTranslation({6.0F, 6.8F, -0.15F});
    bgCloudTrA->SetScale({7.5F, 3.2F, 1.0F});
    bgCloudGoA->AddComponent<Spark::SpriteComponent>(
            bgCloudTex, Spark::Vector4{1.0F, 1.0F, 1.0F, 0.82F}, Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 4);
    bgCloudGoA->AddComponent<Spark::BlendModeComponent>(Spark::SceneBlendMode::AlphaOver);
    {
        auto* parallax = bgCloudGoA->AddComponent<Spark::ParallaxLayerComponent>();
        parallax->SetFactorX(0.12F);
        parallax->SetDriftMode(Spark::ParallaxDriftMode::SineHorizontal);
        parallax->SetDriftAmplitude(0.35F);
        parallax->SetDriftFrequencyHz(0.22F);
    }
    roots.Track(bgCloudGoA);

    bgCloudGoB = world.Entities().Create();
    bgCloudGoB->GetName() = Spark::Utf8String("PlatBgCloudB");
    bgCloudTrB = bgCloudGoB->AddComponent<Spark::TransformComponent>();
    bgCloudTrB->SetTranslation({34.0F, 7.4F, -0.14F});
    bgCloudTrB->SetScale({9.0F, 3.8F, 1.0F});
    bgCloudGoB->AddComponent<Spark::SpriteComponent>(
            bgCloudTex, Spark::Vector4{1.0F, 1.0F, 1.0F, 0.74F}, Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 5);
    bgCloudGoB->AddComponent<Spark::BlendModeComponent>(Spark::SceneBlendMode::AlphaOver);
    {
        auto* parallax = bgCloudGoB->AddComponent<Spark::ParallaxLayerComponent>();
        parallax->SetFactorX(0.10F);
        parallax->SetDriftMode(Spark::ParallaxDriftMode::SineHorizontal);
        parallax->SetDriftAmplitude(0.45F);
        parallax->SetDriftFrequencyHz(0.17F);
        parallax->SetDriftPhase(1.4F);
    }
    roots.Track(bgCloudGoB);

    goalGlowGo = world.Entities().Create();
    goalGlowGo->GetName() = Spark::Utf8String("PlatGoalGlow");
    goalGlowTr = goalGlowGo->AddComponent<Spark::TransformComponent>();
    goalGlowTr->SetTranslation({kGoalCenterX, kGoalCenterY + 0.35F, 0.02F});
    goalGlowTr->SetScale({1.6F, 1.6F, 1.0F});
    goalGlowGo->AddComponent<Spark::SpriteComponent>(
            hudWhiteTex,
            Spark::Vector4{1.0F, 0.88F, 0.35F, 0.18F},
            Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            15);
    goalGlowGo->AddComponent<Spark::BlendModeComponent>(Spark::SceneBlendMode::Additive);
    goalGlowGo->SetActive(false);
    roots.Track(goalGlowGo);

    goalFlagGo = world.Entities().Create();
    goalFlagGo->GetName() = Spark::Utf8String("PlatGoalFlag");
    goalFlagTr = goalFlagGo->AddComponent<Spark::TransformComponent>();
    goalFlagTr->SetTranslation({kGoalCenterX, kGoalCenterY + 0.95F, 0.03F});
    goalFlagTr->SetScale({1.35F, 2.1F, 1.0F});
    goalFlagGo->AddComponent<Spark::SpriteComponent>(
            goalFlagTex,
            Spark::Vector4{1.0F, 1.0F, 1.0F, 1.0F},
            Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            18);
    goalFlagGo->AddComponent<Spark::SpriteLighting2DComponent>(
            SpriteLighting2DMode::PulseEmission,
            Spark::Vector4{1.0F, 0.92F, 0.45F, 1.0F},
            Spark::Vector4{1.35F, 0.42F, 0.0F, 0.0F});
    roots.Track(goalFlagGo);
}

void Platformer2DDemo::WireParallaxLayers() noexcept
{
    auto wire = [&](Spark::GameObject* object) {
        if (object == nullptr) {
            return;
        }
        if (Spark::ParallaxLayerComponent* parallax = object->GetComponent<Spark::ParallaxLayerComponent>()) {
            parallax->SetCameraReference(mainCameraGo);
            parallax->SetAnchorWorld({kBackgroundAnchorX, 0.0F, 0.0F});
        }
    };
    wire(bgSkyGo);
    wire(bgMountainsGo);
    wire(bgHillsGo);
    wire(bgCloudGoA);
    wire(bgCloudGoB);
}

void Platformer2DDemo::UpdateGoalPresentation(const float deltaSeconds) noexcept
{
    const bool goalReached = gameState != nullptr && gameState->IsState(Spark::GameFlowState::Victory);
    goalPulse += deltaSeconds;
    const float pulse = 0.92F + 0.08F * std::sin(goalPulse * (goalReached ? 5.5F : 2.8F));
    if (goalGlowTr != nullptr) {
        const float glowScale = goalReached ? 2.2F : 1.6F;
        goalGlowTr->SetScale({glowScale * pulse, glowScale * pulse, 1.0F});
    }
    if (goalFlagTr != nullptr) {
        const float sway = std::sin(goalPulse * 3.4F) * 0.06F;
        goalFlagTr->SetRotation(Spark::Quaternion::FromAxisAngle(Spark::Vector3::UnitZ, sway));
        goalFlagTr->SetScale({1.35F * pulse, 2.1F * pulse, 1.0F});
    }
}

void Platformer2DDemo::RefreshStatusHud() noexcept
{
    const bool goalReached = gameState != nullptr && gameState->IsState(Spark::GameFlowState::Victory);
    if (goalReached) {
        std::snprintf(
                statusHudBuffer,
                sizeof(statusHudBuffer),
                "Gems %d/%d  |  Goal reached!  |  Enemies %d/%d",
                gemsCollected,
                gemsTotal,
                enemySquad.GetDefeatedCount(),
                Platformer2D::Config::kEnemyCount);
    } else {
        std::snprintf(
                statusHudBuffer,
                sizeof(statusHudBuffer),
                "Gems %d/%d  |  Reach the flag  |  Enemies %d/%d",
                gemsCollected,
                gemsTotal,
                enemySquad.GetDefeatedCount(),
                Platformer2D::Config::kEnemyCount);
    }
    helpHud.SetDetail(statusHudBuffer);
}

void Platformer2DDemo::Load(Spark::GameWorld& w, Spark::IEngineContext& context)
{
    engineContext = &context;
    Unload(w);

    roots.Clear();
    for (std::size_t gi = 0; gi < gemObjects.GetSize(); ++gi) {
        if (gemObjects[gi] != nullptr) {
            w.DestroyGameObject(gemObjects[gi]);
        }
    }
    gemObjects.Clear();
    gemBasePositions.Clear();
    enemySquad.Unload(w);
    playerBullets.Shutdown(w);
    enemyBullets.Shutdown(w);
    explosions.Shutdown();
    healthHud.Shutdown(w);

    gemsCollected = 0;
    gemsTotal = 0;
    goalPulse = 0.0F;
    sceneTime = 0.0F;

    PhysicsWorld2DSettings& phys = physics.GetWorld2D().GetSettings();
    phys.gravityY = -32.0F;
    phys.maxFallSpeed = 46.0F;
    phys.resolveDynamicVsDynamic = false;
    phys.jointIterations = 4;
    gemsTotal = kGemCount;
    facingLeft = false;
    authoredLevelActive = false;
    levelLoadError.Clear();
    levelRoot = nullptr;
    levelSceneId = Spark::kInvalidSceneInstanceId;
    sceneTime = 0.0F;
    playerBaseScaleX = kPlayerHalfW * 2.0F;
    playerBaseScaleY = kPlayerHalfH * 2.0F;

    platformTilesTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("PlatTilesheet"));
    platformUsingKenneyTilesheet = TryLoadKenneySimplifiedPlatformerTilesheet(*platformTilesTex);
    if (!platformUsingKenneyTilesheet) {
        *platformTilesTex = Spark::Texture2D::CreateCheckerboard(
                256,
                32,
                Spark::Vector3{0.42F, 0.36F, 0.30F},
                Spark::Vector3{0.18F, 0.52F, 0.34F});
        platformTilesTex->GetName() = Spark::Utf8String("PlatCheckerFallback");
    }
    w.Assets().RegisterTexture(platformTilesTex, "spark/plat/kenney_simplified_tilesheet");

    playerAtlasTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("PlatPlayerAtlas"));
    if (!TryBuildKenneyPlayerAtlas(*playerAtlasTex, playerAtlasColumns)) {
        *playerAtlasTex = MakePlayerRunAtlasFallback();
        playerAtlasColumns = 5U;
    }
    w.Assets().RegisterTexture(playerAtlasTex, "spark/plat/player_atlas");

    {
        const Spark::DemoAssets::PlatformerEnemyAtlasResult enemyAtlas = BuildPlatformerEnemyAtlas();
        enemyAtlasTex = Spark::MakeShared<Spark::Texture2D>(Spark::MoveTemp(enemyAtlas.texture));
        enemyAtlasColumns = enemyAtlas.columns;
        enemyIdleUv = SpriteAnimatorComponent::ComputeUniformGridUv(
                enemyAtlasColumns, 1U, 0U, enemyAtlasTex->GetWidth(), enemyAtlasTex->GetHeight());
        enemyAttackUv = enemyAtlasColumns >= 2U
                ? SpriteAnimatorComponent::ComputeUniformGridUv(
                          enemyAtlasColumns, 1U, 1U, enemyAtlasTex->GetWidth(), enemyAtlasTex->GetHeight())
                : enemyIdleUv;
        w.Assets().RegisterTexture(enemyAtlasTex, "spark/plat/enemy_atlas");
    }

    playerBulletTex = Spark::MakeShared<Spark::Texture2D>(MakePlayerBulletTextureFallback());
    enemyBulletTex = Spark::MakeShared<Spark::Texture2D>(MakeEnemyBulletTextureFallback());
    hudWhiteTex = MakeHudWhitePixelTexture();
    w.Assets().RegisterTexture(playerBulletTex, "spark/plat/player_bullet");
    w.Assets().RegisterTexture(enemyBulletTex, "spark/plat/enemy_bullet");
    w.Assets().RegisterTexture(hudWhiteTex, "spark/plat/hud_white");

    gemTex = Spark::MakeShared<Spark::Texture2D>(Spark::Utf8String("PlatGem"));
    if (!TryLoadKenneyGemCollectible(*gemTex)) {
        *gemTex = MakeGemTextureFallback();
        gemTex->GetName() = Spark::Utf8String("PlatGemFallback");
    }
    w.Assets().RegisterTexture(gemTex, "spark/plat/gem_collectible");
    playerNormalTex = Spark::MakeShared<Spark::Texture2D>(
            Spark::Texture2D::CreateNormalAtlasForUniformGrid(
                    playerAtlasColumns,
                    kPlayerAtlasRows,
                    playerAtlasTex ? std::max(1U, playerAtlasTex->GetWidth() / std::max(1U, playerAtlasColumns)) : 32U,
                    playerAtlasTex ? std::max(1U, playerAtlasTex->GetHeight() / std::max(1U, kPlayerAtlasRows)) : 32U));
    playerNormalTex->GetName() = Spark::Utf8String("spark/plat/player_normal_atlas");
    w.Assets().RegisterTexture(playerNormalTex, "spark/plat/player_normal_atlas");

    sfxJump = LoadPlatformerSfx("assets/audio/jump.wav");
    sfxCoin = LoadPlatformerSfx("assets/audio/coin.wav");
    sfxExplosion = LoadPlatformerSfx("assets/audio/explosion.wav");
    sfxHurt = LoadPlatformerSfx("assets/audio/hurt.wav");
    sfxPowerUp = LoadPlatformerSfx("assets/audio/power_up.wav");

    if (audioEngine != nullptr) {
        audioEngine->ClearBackgroundMusic();
        audioEngine = nullptr;
    }
    audioEngine = context.TryGetSoundEngine();
    if (audioEngine != nullptr && audioEngine->IsRunning()) {
        if (Spark::SharedPtr<Spark::SoundClip> bgm = LoadPlatformerBgm()) {
            audioEngine->SetBackgroundMusic(bgm, 0.28F, true);
        }
    }

    gameFlow.LoadProgressFromDisk(GameSave::DefaultSlotPath().CStr());

    for (int i = 0; i < kPlatformCount; ++i) {
        const float x0 = kPlatforms[i][0];
        const float y0 = kPlatforms[i][1];
        const float x1 = kPlatforms[i][2];
        const float y1 = kPlatforms[i][3];
        const float cx = (x0 + x1) * 0.5F;
        const float cy = (y0 + y1) * 0.5F;
        const float sx = std::abs(x1 - x0);
        const float sy = std::abs(y1 - y0);
        Spark::GameObject* go = w.Entities().Create();
        go->GetName() = Spark::Utf8String("Plat");
        Spark::TransformComponent* tr = go->AddComponent<Spark::TransformComponent>();
        tr->SetTranslation({cx, cy, 0.01F + 0.001F * static_cast<float>(i)});
        tr->SetScale({sx, sy, 1.0F});
        const Spark::Vector4 platTint =
                (i == 9) ? Spark::Vector4{1.0F, 0.52F, 0.22F, 1.0F} : Spark::Vector4{0.95F, 0.92F, 0.88F, 1.0F};
        go->AddComponent<Spark::SpriteComponent>(
                platformTilesTex,
                platTint,
                platformUsingKenneyTilesheet
                        ? KenneySimplifiedPlatformerTileUv(kPlatformTileNumbers[static_cast<std::size_t>(i)])
                        : Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
                40 + i);
        go->AddComponent<Spark::BoxCollider2DComponent>();
        if (i == 10) {
            go->AddComponent<Spark::PhysicsMaterial2DComponent>(0.08F, 0.05F);
        }
        if (i == 5 || i == 11) {
            go->AddComponent<Spark::OneWayPlatform2DComponent>();
        }
        if (i == 9) {
            Spark::GameObject* lava = w.Entities().Create();
            lava->GetName() = Spark::Utf8String("PlatLavaZone");
            lava->SetParent(go);
            Spark::TransformComponent* lavaTr = lava->AddComponent<Spark::TransformComponent>();
            lavaTr->SetTranslation({0.0F, sy * 0.48F, 0.025F});
            auto* lavaZone = lava->AddComponent<Spark::DamageZone2DComponent>();
            lavaZone->SetHalfExtents({sx * 0.46F, 0.22F});
            lavaZone->SetDamagePerSecond(Platformer2D::Config::kLavaDamagePerSecond);
            Spark::PhysicsQueryFilter2D hazardFilter{};
            hazardFilter.queryCategoryBits = Platformer2D::Config::kHazardQueryCategoryBits;
            hazardFilter.queryMaskBits = Platformer2D::Config::kPlayerHurtboxCategoryBits;
            hazardFilter.hitSolids = false;
            hazardFilter.hitTriggers = true;
            lavaZone->SetTargetFilter(hazardFilter);
            roots.Track(lava);
        }
        roots.Track(go);
    }

    playerObject = w.Entities().Create();
    playerObject->GetName() = Spark::Utf8String("Player");
    playerTr = playerObject->AddComponent<Spark::TransformComponent>();
    playerTr->SetScale({playerBaseScaleX, playerBaseScaleY, 1.0F});
    playerCharFsm = playerObject->AddComponent<Spark::Sprite2DCharacterAnimFsmComponent>();
    playerObject->AddComponent<Spark::SpriteComponent>(
            playerAtlasTex,
            Spark::Vector4{1.02F, 0.98F, 0.94F, 1.0F},
            SpriteAnimatorComponent::ComputeUniformGridUv(
                    playerAtlasColumns,
                    kPlayerAtlasRows,
                    0,
                    playerAtlasTex->GetWidth(),
                    playerAtlasTex->GetHeight()),
            500);
    if (auto* playerLit = playerObject->AddComponent<Spark::SpriteLighting2DComponent>(
                SpriteLighting2DMode::NormalMapped,
                Spark::Vector4{1.0F, 0.32F, 0.9F, 1.0F},
                Spark::Vector4{})) {
        playerLit->SetNormalMap(playerNormalTex);
    }
    Spark::GameObject* playerTorch = w.Entities().Create();
    playerTorch->GetName() = Spark::Utf8String("PlayerTorchLight");
    playerTorch->SetParent(playerObject);
    playerTorch->AddComponent<Spark::TransformComponent>()->SetTranslation({0.0F, 0.35F, 0.0F});
    if (auto* torchLight = playerTorch->AddComponent<Spark::PointLight2DComponent>(
                Spark::Vector3{1.0F, 0.88F, 0.72F}, 2.2F, 7.5F)) {
        torchLight->SetFlicker(true, 0.22F, 11.0F);
    }
    roots.Track(playerTorch);
    playerAnim = playerObject->AddComponent<Spark::SpriteAnimatorComponent>();
    playerAnim->SetUniformGrid(playerAtlasColumns, kPlayerAtlasRows);
    playerAnim->AddClip(SpriteAnimationClip{0, 1, 1.0F, true});
    playerAnim->AddClip(SpriteAnimationClip{1, 2, 10.0F, true});
    playerAnim->AddClip(SpriteAnimationClip{1, 1, 18.0F, false});
    playerAnim->AddClip(SpriteAnimationClip{2, 1, 14.0F, false});
    playerAnim->SetClipIndex(0);
    playerCharFsm->SetLocomotionClips(0, 1);
    playerCharFsm->SetCombatClips(2, 3);
    playerCharFsm->SetLocomotionSource(Sprite2DAnimLocomotionSource::HorizontalAbsVelX);
    playerCharFsm->SetMoveSpeedThreshold(0.8F);
    playerObject->AddComponent<Spark::BoxCollider2DComponent>();
    playerRb = playerObject->AddComponent<Spark::Rigidbody2DComponent>(Spark::RigidbodyBodyType2D::Dynamic, 1.0F);
    playerController = playerObject->AddComponent<Spark::CharacterController2DComponent>();
    playerController->SetMoveSpeed(Platformer2D::Config::kPlayerMoveSpeed);
    playerController->SetJumpSpeed(Platformer2D::Config::kPlayerJumpSpeed);
    playerMelee = playerObject->AddComponent<Spark::AnimationHitbox2DComponent>();
    playerMelee->SetClipIndex(2U);
    playerMelee->SetStartLocalFrame(0U);
    playerMelee->SetEndLocalFrame(0U);
    playerMelee->SetShape(Spark::AnimationHitbox2DShape::Arc);
    playerMelee->SetRadius(Platformer2D::Config::kMeleeHitRadius);
    playerMelee->SetArcHalfAngleRadians(Platformer2D::Config::kMeleeArcHalfAngleRadians);
    playerMelee->SetLocalOffset({Platformer2D::Config::kPlayerHalfW * 0.95F, 0.0F});
    playerMelee->SetDamagePerHit(1.0F);
    Spark::PhysicsQueryFilter2D meleeFilter{};
    meleeFilter.queryCategoryBits = Platformer2D::Config::kWeaponQueryCategoryBits;
    meleeFilter.queryMaskBits = Platformer2D::Config::kEnemyHurtboxCategoryBits;
    meleeFilter.hitSolids = false;
    meleeFilter.hitTriggers = true;
    playerMelee->SetQueryFilter(meleeFilter);
    playerHealth = playerObject->AddComponent<Spark::HealthComponent>(Platformer2D::Config::kPlayerMaxHealth);
    playerDamageable = playerObject->AddComponent<Spark::DamageableComponent>();
    Spark::GameObject* playerHurtboxGo = w.Entities().Create();
    playerHurtboxGo->GetName() = Spark::Utf8String("PlayerHurtbox");
    playerHurtboxGo->SetParent(playerObject);
    playerHurtboxGo->AddComponent<Spark::TransformComponent>();
    auto* playerHurtbox = playerHurtboxGo->AddComponent<Spark::Hurtbox2DComponent>();
    playerHurtbox->SetShape(Spark::Hurtbox2DShape::Box);
    playerHurtbox->SetHalfExtents({kPlayerHalfW, kPlayerHalfH});
    playerHurtbox->SetCategoryBits(Platformer2D::Config::kPlayerHurtboxCategoryBits);
    playerHurtbox->SetMaskBits(Spark::CollisionFilter2D::AllLayersMask());
    playerHurtboxGo->AddComponent<Spark::Rigidbody2DComponent>(Spark::RigidbodyBodyType2D::Static, 0.0F);
    roots.Track(playerHurtboxGo);
    playerObject->AddComponent<Spark::SoundCueComponent>();
    auto* actionMap = playerObject->AddComponent<Spark::InputActionMapComponent>();
    actionMap->BindAxis1DWithGamepadStick(
            "MoveX",
            GLFW_KEY_A,
            GLFW_KEY_D,
            GLFW_GAMEPAD_AXIS_LEFT_X,
            GLFW_KEY_LEFT,
            GLFW_KEY_RIGHT);
    actionMap->BindButtonWithGamepad("Jump", GLFW_KEY_SPACE, GLFW_GAMEPAD_BUTTON_A);
    actionMap->BindButtonWithGamepad("Drop", GLFW_KEY_S, GLFW_GAMEPAD_BUTTON_B, GLFW_KEY_DOWN);
    actionMap->BindButtonWithGamepad("Attack", GLFW_KEY_J, GLFW_GAMEPAD_BUTTON_X);
    playerInput = playerObject->AddComponent<Spark::PlayerInputComponent>();
    playerInput->SetActionMap(actionMap);
    roots.Track(playerObject);

    gameFlowGo = w.Entities().Create();
    gameFlowGo->GetName() = Spark::Utf8String("PlatGameFlow");
    gameState = gameFlowGo->AddComponent<Spark::GameStateComponent>(Spark::GameFlowState::Playing);
    gameFlow.Bind(gameState, &persistentData);
    gameState->SetOnTransition([this](Spark::GameFlowState, Spark::GameFlowState next, Spark::GameObject&) {
        if (next == Spark::GameFlowState::Victory) {
            gameFlow.SyncProgressFromGameplay(
                    gemsCollected, gemsTotal, enemySquad.GetDefeatedCount(), true);
            gameFlow.SaveProgressToDisk(GameSave::DefaultSlotPath().CStr());
        }
        if (next != Spark::GameFlowState::Victory) {
            return;
        }
        if (goalGlowGo != nullptr) {
            goalGlowGo->SetActive(true);
        }
        explosions.SpawnGoalCelebration(kGoalCenterX, kGoalCenterY);
        if (playerObject != nullptr && sfxPowerUp.Get() != nullptr) {
            DemoAudio::QueueCue(*playerObject, sfxPowerUp, 1.0F);
        } else if (engineContext != nullptr) {
            DemoPlayProceduralClip(*engineContext, DemoSfx::ClipPlatformerGoal(), 0.95F);
        }
        if (cameraShake != nullptr) {
            cameraShake->AddImpulse({0.22F, 0.14F}, 0.35F, 26.0F);
        }
    });
    roots.Track(gameFlowGo);

    healthHud.Initialize(w, hudWhiteTex, roots);
    SpawnBackgroundLayers(w);

    goalTriggerGo = w.Entities().Create();
    goalTriggerGo->GetName() = Spark::Utf8String("PlatGoalTrigger");
    Spark::TransformComponent* goalTriggerTr = goalTriggerGo->AddComponent<Spark::TransformComponent>();
    goalTriggerTr->SetTranslation({kGoalCenterX, kGoalCenterY, 0.0F});
    goalTriggerGo->AddComponent<Spark::TriggerVolume2DComponent>(
            Spark::TriggerVolume2DShape::Box,
            Spark::Vector2{kGoalHalfW, kGoalHalfH});
    auto* goalFlow = goalTriggerGo->AddComponent<Spark::GameFlowTriggerComponent>();
    goalFlow->SetSource(Spark::GameFlowTriggerSource::TriggerEnter);
    goalFlow->SetTargetState(Spark::GameFlowState::Victory);
    goalFlow->SetInstigatorNameFilter("Player");
    goalFlow->SetStateOwner(gameFlowGo);
    roots.Track(goalTriggerGo);

    for (int gi = 0; gi < kGemCount; ++gi) {
        Spark::GameObject* gem = w.Entities().Create();
        gem->GetName() = Spark::Utf8String("PlatGem");
        Spark::TransformComponent* gtr = gem->AddComponent<Spark::TransformComponent>();
        gtr->SetTranslation(
                {kGemSpawns[static_cast<std::size_t>(gi)][0],
                 kGemSpawns[static_cast<std::size_t>(gi)][1],
                 0.05F + 0.0003F * static_cast<float>(gi)});
        gtr->SetScale({kGemDrawScale, kGemDrawScale, 1.0F});
        gem->AddComponent<Spark::SpriteComponent>(
                gemTex,
                Spark::Vector4{1.0F, 1.0F, 1.0F, 1.0F},
                Spark::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
                620 + gi);
        gem->AddComponent<Spark::TriggerVolume2DComponent>(
                Spark::TriggerVolume2DShape::Circle,
                Spark::Vector2{0.5F, 0.5F},
                Spark::Vector2::Zero);
        auto* trigger = gem->GetComponent<Spark::TriggerVolume2DComponent>();
        if (trigger != nullptr) {
            trigger->SetRadius(0.55F);
        }
        auto* pickup = gem->AddComponent<Spark::PickupComponent>();
        pickup->SetItemId("gem");
        pickup->SetOnCollected([this, gem](Spark::GameObject& /*collector*/, const char*, int) {
            if (gem != nullptr) {
                if (Spark::TransformComponent* gtrLocal = gem->GetComponent<Spark::TransformComponent>()) {
                    const Spark::Vector3 gpos = gtrLocal->GetLocalTransform().translation;
                    explosions.SpawnGemPickup(gpos.x, gpos.y);
                }
                for (std::size_t idx = 0; idx < gemObjects.GetSize(); ++idx) {
                    if (gemObjects[idx] == gem) {
                        gemObjects[idx] = nullptr;
                        break;
                    }
                }
            }
            ++gemsCollected;
            if (playerObject != nullptr && sfxCoin.Get() != nullptr) {
                DemoAudio::QueueCue(*playerObject, sfxCoin, 0.95F);
            } else if (engineContext != nullptr) {
                DemoPlayProceduralClip(*engineContext, DemoSfx::ClipGemCollect(), 0.88F);
            }
        });
        gemObjects.PushBack(gem);
        gemBasePositions.PushBack(
                {kGemSpawns[static_cast<std::size_t>(gi)][0], kGemSpawns[static_cast<std::size_t>(gi)][1]});
    }

    enemySquad.Load(w, enemyAtlasTex, enemyIdleUv, enemyAttackUv);
    for (std::size_t ei = 0; ei < enemySquad.Enemies().GetSize(); ++ei) {
        Spark::Platformer2D::EnemySquad::Enemy& enemy = enemySquad.Enemies()[ei];
        Spark::GameObject* enemyGo = enemy.TryResolve(w);
        if (enemyGo == nullptr) {
            continue;
        }
        if (Spark::HealthComponent* hp = enemyGo->GetComponent<Spark::HealthComponent>()) {
            hp->SetOnDeath([this](Spark::GameObject& self, Spark::GameObject* /*killer*/) {
                enemySquad.OnEnemyDied(self, explosions);
                if (playerObject != nullptr && sfxExplosion.Get() != nullptr) {
                    DemoAudio::QueueCue(*playerObject, sfxExplosion, 0.92F);
                }
            });
        }
    }

    playerBullets.Initialize(
            w,
            playerBulletTex,
            Platformer2D::Config::kMaxPlayerBullets,
            740,
            Spark::Utf8String("PlatPlayerBullet"),
            roots);
    enemyBullets.Initialize(
            w,
            enemyBulletTex,
            Platformer2D::Config::kMaxEnemyBullets,
            760,
            Spark::Utf8String("PlatEnemyBullet"),
            roots);
    enemyBullets.SetTargetHitHandler(
            [this](Platformer2D::BulletPool::Slot& /*slot*/,
                   Spark::GameObject& victim,
                   const float applied) {
                playerCombat.OnPlayerDamagedByEnemyBullet(
                        victim,
                        playerObject,
                        applied,
                        playerCharFsm,
                        playerObject,
                        sfxHurt);
            });
    explosions.Initialize(w);

    Spark::GameObject* playerSpawnGo = w.Entities().Create();
    playerSpawnGo->GetName() = Spark::Utf8String("PlatPlayerSpawn");
    Spark::TransformComponent* playerSpawnTr = playerSpawnGo->AddComponent<Spark::TransformComponent>();
    playerSpawnTr->SetTranslation(
            {Platformer2D::Config::kPlayerSpawnX, kGroundSurfaceY + kPlayerHalfH, 0.04F});
    auto* playerSpawnMarker = playerSpawnGo->AddComponent<Spark::SpawnPoint2DComponent>();
    playerSpawnMarker->SetSpawnName("Player");
    playerSpawnMarker->SetUseTransformFacing(false);
    playerSpawnMarker->SetFacingRadians(0.0F);
    roots.Track(playerSpawnGo);

    const Spark::SceneSpawnPose2D spawnPose = Spark::FindSpawnPoint2D(w, "Player");
    playerSpawnPosition = spawnPose.found ? spawnPose.position
                                          : Spark::Vector3{
                                                    Platformer2D::Config::kPlayerSpawnX,
                                                    kGroundSurfaceY + kPlayerHalfH,
                                                    0.04F};
    RespawnPlayerAtSpawn();
    healthHud.SetHealth(Platformer2D::Config::kPlayerMaxHealth, Platformer2D::Config::kPlayerMaxHealth);

    Spark::GameObject* cameraBoundsGo = w.Entities().Create();
    cameraBoundsGo->GetName() = Spark::Utf8String("PlatCameraBounds");
    Spark::TransformComponent* cameraBoundsTr = cameraBoundsGo->AddComponent<Spark::TransformComponent>();
    cameraBoundsTr->SetTranslation(
            {Platformer2D::Config::kCameraBoundsCenterX, Platformer2D::Config::kCameraBoundsCenterY, 0.0F});
    auto* levelCameraBounds = cameraBoundsGo->AddComponent<Spark::CameraBounds2DComponent>();
    levelCameraBounds->SetHalfExtents(
            {Platformer2D::Config::kCameraBoundsHalfW, Platformer2D::Config::kCameraBoundsHalfH});
    roots.Track(cameraBoundsGo);

    mainCameraGo = w.Entities().Create();
    mainCameraGo->GetName() = Spark::Utf8String("MainCamera");
    roots.Track(mainCameraGo);
    Spark::TransformComponent* camTr = mainCameraGo->AddComponent<Spark::TransformComponent>();
    camTr->SetTranslation(
            {playerSpawnPosition.x, playerSpawnPosition.y + 1.2F, 0.0F});
    Spark::Camera2DComponent* cam = mainCameraGo->AddComponent<Spark::Camera2DComponent>();
    cam->SetHalfExtentY(8.5F);
    cam->SetPriority(100);
    cameraRig = mainCameraGo->AddComponent<Spark::Camera2DRigComponent>();
    cameraRig->SetMode(Spark::Camera2DRigMode::BoundedFollow);
    cameraRig->SetTarget(playerObject);
    cameraRig->SetTargetOffset({0.0F, 1.48F, 0.0F});
    cameraRig->SetFollowSmoothRate(7.5F);
    cameraRig->SetUseBounds(true);
    cameraShake = mainCameraGo->AddComponent<Spark::ScreenShakeComponent>();
    WireParallaxLayers();

    physics.GetQueries2D().RebuildStatics(w);

    helpHud.Mount(w, "2D platformer", DemoHelpHud::Style::DarkOnBright);
    helpHud.SetScreenOffset(Spark::DemoHud::kScreenMargin, 58.0F);
    helpHud.SetControlHints("WASD move | Space jump | S drop | J attack | TAB menu");
    RefreshStatusHud();

    context.GetInput().SetCursorCaptured(false);
}

void Platformer2DDemo::RespawnPlayerAtSpawn() noexcept
{
    if (playerTr != nullptr) {
        playerTr->SetTranslation(playerSpawnPosition);
    }
    if (playerRb != nullptr) {
        playerRb->SetVelocity(Spark::Vector2::Zero);
    }
}

void Platformer2DDemo::Unload(Spark::GameWorld& w)
{
    engineContext = nullptr;
    helpHud.Unmount(w);
    if (audioEngine != nullptr) {
        audioEngine->ClearBackgroundMusic();
        audioEngine = nullptr;
    }
    for (std::size_t gi = 0; gi < gemObjects.GetSize(); ++gi) {
        if (gemObjects[gi] != nullptr) {
            w.DestroyGameObject(gemObjects[gi]);
        }
    }
    gemObjects.Clear();
    gemBasePositions.Clear();
    if (sceneManager != nullptr && levelSceneId != Spark::kInvalidSceneInstanceId) {
        sceneManager->UnloadScene(levelSceneId);
        levelSceneId = Spark::kInvalidSceneInstanceId;
    }
    levelRoot = nullptr;
    levelLoadSession.Reset();
    sceneManager.Reset();
    authoredLevelActive = false;
    levelLoadError.Clear();

    enemySquad.Unload(w);
    playerBullets.Shutdown(w);
    enemyBullets.Shutdown(w);
    explosions.Shutdown();
    healthHud.Shutdown(w);
    roots.DestroyAll(w);

    gemTex.Reset();
    platformTilesTex.Reset();
    playerAtlasTex.Reset();
    playerNormalTex.Reset();
    enemyAtlasTex.Reset();
    playerBulletTex.Reset();
    enemyBulletTex.Reset();
    hudWhiteTex.Reset();
    bgSkyTex.Reset();
    bgHillsTex.Reset();
    bgMountainsTex.Reset();
    bgCloudTex.Reset();
    goalFlagTex.Reset();
    sfxJump.Reset();
    sfxCoin.Reset();
    sfxExplosion.Reset();
    sfxHurt.Reset();
    sfxPowerUp.Reset();
    bgSkyGo = nullptr;
    bgSkyTr = nullptr;
    bgMountainsGo = nullptr;
    bgMountainsTr = nullptr;
    bgHillsGo = nullptr;
    bgHillsTr = nullptr;
    bgCloudGoA = nullptr;
    bgCloudTrA = nullptr;
    bgCloudGoB = nullptr;
    bgCloudTrB = nullptr;
    goalFlagGo = nullptr;
    goalFlagTr = nullptr;
    goalGlowGo = nullptr;
    goalGlowTr = nullptr;
    goalTriggerGo = nullptr;
    playerObject = nullptr;
    playerTr = nullptr;
    playerRb = nullptr;
    playerController = nullptr;
    playerMelee = nullptr;
    playerHealth = nullptr;
    playerDamageable = nullptr;
    playerAnim = nullptr;
    playerCharFsm = nullptr;
    playerInput = nullptr;
    mainCameraGo = nullptr;
    cameraRig = nullptr;
    cameraShake = nullptr;
    gameFlowGo = nullptr;
    gameState = nullptr;

    physics = PhysicsSubsystem{};
    gemsCollected = 0;
    gemsTotal = 0;
    goalPulse = 0.0F;
    sceneTime = 0.0F;
    facingLeft = false;
}

void Platformer2DDemo::Simulate(
        const Spark::FrameTiming& timing,
        Spark::IEngineContext& context,
        Spark::GameWorld& world)
{
    // Canonical 2D frame (SparkDemo): this hook runs before Game::OnUpdate → RunDefaultSlice.
    // (1) Input + rules that must precede component OnUpdate / physics.
    // (2) world.Physics(physics).Simulate2D + world.Simulation().RunGameplaySlice().
    // (3) Rules that consume physics (projectiles, pickups, HUD).
    // Components, VFX, and audio cues pump in RunDefaultSlice — do not call ProcessVfx here.
    engineContext = &context;
    sceneTime += timing.deltaTimeSeconds;
    const float dt = timing.deltaTimeSeconds;
    const Platformer2D::BulletProfile playerBulletProfile = MakePlayerBulletProfile();
    const Platformer2D::BulletProfile enemyBulletProfile = MakeEnemyBulletProfile();
    const bool gameplayActive = gameState == nullptr || gameState->IsState(Spark::GameFlowState::Playing);

    if (context.GetInput().IsKeyPressedThisFrame(GLFW_KEY_ESCAPE)) {
        gameFlow.TogglePause();
    }

    playerCombat.TickCooldown(dt, playerDamageable);

    // --- (1) Pre-slice: input + locomotion intent ---
    if (gameplayActive && playerInput != nullptr && playerObject != nullptr) {
        playerInput->Refresh(*playerObject, context);
    }

    if (gameplayActive && playerController != nullptr && playerTr != nullptr && playerInput != nullptr) {
        const float run = playerInput->GetActionAxis1D("MoveX");
        const bool attackPressed = playerInput->WasActionPressedThisFrame("Attack");
        if (playerCharFsm != nullptr && attackPressed) {
            playerCharFsm->RequestAttack();
        }
        if (std::abs(run) > 0.5F) {
            facingLeft = (run < 0.0F);
        }
        playerTr->SetScale({facingLeft ? -playerBaseScaleX : playerBaseScaleX, playerBaseScaleY, 1.0F});

        playerController->SetMoveInputX(run);
        if (playerInput->IsActionPressed("Drop")) {
            playerController->SetDropThroughOneWay(true);
        }
        const bool jumpPressed =
                playerInput->WasActionPressedThisFrame("Jump") && playerController->IsGrounded();
        if (jumpPressed) {
            playerController->RequestJump();
            const Spark::Vector3 jp = playerTr->GetLocalTransform().translation;
            explosions.SpawnJumpRing(jp.x, jp.y - kPlayerHalfH * 0.85F);
            if (playerObject != nullptr && sfxJump.Get() != nullptr) {
                DemoAudio::QueueCue(*playerObject, sfxJump, 0.95F);
            } else {
                DemoPlayProceduralClip(context, ProceduralSoundPresets::Get(ProceduralSoundPreset::Jump), 0.72F);
            }
        }
    }

    // --- (2) Physics + post-physics gameplay flush ---
    world.Physics(physics).Simulate2D(timing);
    world.Simulation().RunGameplaySlice();

    // --- (3) Post-physics game rules ---
    if (playerTr != nullptr) {
        const bool attackPressed =
                playerInput != nullptr && playerInput->WasActionPressedThisFrame("Attack");
        const Spark::Vector3 p = playerTr->GetLocalTransform().translation;
        const float healthBefore = playerHealth != nullptr ? playerHealth->GetCurrent() : 0.0F;
        const bool fired = playerCombat.TryFireOnAttackPressed(
                attackPressed,
                p.x,
                p.y,
                facingLeft,
                playerObject,
                playerBullets,
                playerBulletProfile);
        if (fired) {
            const float dirX = facingLeft ? -1.0F : 1.0F;
            explosions.SpawnMuzzleFlash(
                    p.x + dirX * (kPlayerHalfW * 0.85F),
                    p.y + kPlayerHalfH * 0.12F);
            DemoPlayProceduralClip(context, ProceduralSoundPresets::Get(ProceduralSoundPreset::AttackSwing), 0.82F);
        }

        enemySquad.Tick(dt, sceneTime, p.x, p.y, enemyBullets, enemyBulletProfile);
        playerBullets.Tick(dt, context, -18.0F, 54.0F, -14.0F, 12.0F);
        enemyBullets.Tick(dt, context, -18.0F, 54.0F, -14.0F, 12.0F);

        if (playerHealth != nullptr && playerHealth->GetCurrent() < healthBefore) {
            explosions.SpawnPlayerHurt(p.x, p.y);
            if (cameraShake != nullptr) {
                cameraShake->AddImpulse({0.16F, 0.10F}, 0.22F, 30.0F);
            }
        }

        if (playerController != nullptr) {
            const bool groundedNow = playerController->IsGrounded();
            const bool justLanded = groundedNow && !playerController->WasGroundedLastFrame();
            const float landingVelY = playerRb != nullptr ? playerRb->GetVelocity().y : 0.0F;
            if (justLanded && landingVelY < -2.5F) {
                const ProceduralSoundPreset landPreset =
                        landingVelY < -7.0F ? ProceduralSoundPreset::LandHard : ProceduralSoundPreset::LandSoft;
                DemoPlayProceduralClip(context, ProceduralSoundPresets::Get(landPreset), 0.55F);
                explosions.SpawnLandDust(p.x, p.y - kPlayerHalfH);
            }
        }
        if (playerHealth != nullptr && !playerHealth->IsAlive()) {
            playerHealth->ResetToFull();
            playerSpawnPosition.z = p.z;
            RespawnPlayerAtSpawn();
            playerCombat.ClearIncomingProjectiles(enemyBullets);
            if (gameState != nullptr) {
                gameState->RequestState(Spark::GameFlowState::Playing);
            }
            if (goalGlowGo != nullptr) {
                goalGlowGo->SetActive(false);
            }
        }

        if (p.y < kFallRespawnY) {
            playerCombat.ClearIncomingProjectiles(enemyBullets);
            if (playerDamageable != nullptr) {
                playerDamageable->ApplyDamage(Platformer2D::Config::kFallDamage, nullptr);
                if (playerHealth != nullptr && !playerHealth->IsAlive()) {
                    playerHealth->ResetToFull();
                }
            }
            playerSpawnPosition.z = p.z;
            RespawnPlayerAtSpawn();
            if (gameState != nullptr) {
                gameState->RequestState(Spark::GameFlowState::Playing);
            }
            if (goalGlowGo != nullptr) {
                goalGlowGo->SetActive(false);
            }
        }

        for (std::size_t gi = 0; gi < gemObjects.GetSize(); ++gi) {
            Spark::GameObject* gem = gemObjects[gi];
            if (gem == nullptr || !gem->IsActiveInHierarchy()) {
                continue;
            }
            Spark::TransformComponent* gtr = gem->GetComponent<Spark::TransformComponent>();
            if (gtr == nullptr) {
                continue;
            }
            const float bob = std::sin(sceneTime * 4.2F + static_cast<float>(gi) * 0.73F) * 0.08F;
            const float spin = std::sin(sceneTime * 2.6F + static_cast<float>(gi) * 0.41F) * 0.04F;
            const float pulse = kGemDrawScale * (0.96F + 0.08F * std::sin(sceneTime * 5.5F + static_cast<float>(gi)));
            const Spark::Vector2 base = gemBasePositions[gi];
            gtr->SetTranslation({base.x, base.y + bob, 0.05F + 0.0003F * static_cast<float>(gi)});
            gtr->SetRotation(Spark::Quaternion::FromAxisAngle(Spark::Vector3::UnitZ, spin));
            gtr->SetScale({pulse, pulse, 1.0F});
        }

        UpdateGoalPresentation(dt);
        RefreshStatusHud();
    }

    enemySquad.FlushPendingDestroys(world);

    if (mainCameraGo != nullptr) {
        if (Spark::Camera2DComponent* cam = mainCameraGo->GetComponent<Spark::Camera2DComponent>()) {
            int fbW = 0;
            int fbH = 0;
            context.GetFramebufferSize(fbW, fbH);
            healthHud.SyncToCamera(*cam, *mainCameraGo, static_cast<float>(fbW), static_cast<float>(fbH));
        }
    }

    if (playerHealth != nullptr) {
        healthHud.SetHealth(playerHealth->GetCurrent(), playerHealth->GetMaximum());
    }

    helpHud.Update(timing, context);
}

void Platformer2DDemo::Render(Spark::Scene& /*scene*/, Spark::GameWorld& world, Spark::IEngineContext& context)
{
    // ECS camera + lit submit via world.Rendering() (see 04-engine-loop.md).
    Spark::LitSceneSubmitOptions litOptions{};
    litOptions.WithDirectionalLight(
                    Spark::Vector3{0.62F, 0.48F, 0.62F}.Normalized(),
                    Spark::Vector3{1.0F, 0.94F, 0.88F},
                    1.05F)
            .WithAmbient(Spark::Vector3{0.22F, 0.28F, 0.38F})
            .WithParticles(true, {}, {})
            .WithSceneTime(sceneTime);
    (void)world.Rendering().SubmitLitWithCamera(context, litOptions);

    Spark::SceneRenderParams* sceneParams = nullptr;
    if (context.TryGetMutableSceneRenderParams(sceneParams) && sceneParams != nullptr) {
        helpHud.PatchSceneRenderParams(*sceneParams, world);
    }
}

}  // namespace Spark
