#include "afire/demo/Platformer2DDemo.hpp"
#include "afire/scene/core/world/WorldSimulation.hpp"
#include "afire/demo/Platformer2DDemo_detail.hpp"
#include "afire/demo/DemoFoundation.hpp"
#include "afire/gameplay/save/GameSave.hpp"
#include "afire/audio/SoundFileLoader.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/ecs/components/animation/AnimationHitbox2DComponent.hpp"
#include "afire/ecs/components/gameplay/DamageableComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/gameplay/PickupComponent.hpp"
#include "afire/ecs/components/physics/2d/CharacterController2DComponent.hpp"
#include "afire/ecs/components/camera/CameraBounds2DComponent.hpp"
#include "afire/ecs/components/gameplay/DamageZone2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Hurtbox2DComponent.hpp"
#include "afire/ecs/components/world/SpawnPoint2DComponent.hpp"
#include "afire/scene/core/spawn/SceneSpawn2D.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/physics/2d/CollisionFilter2D.hpp"
#include "afire/ecs/components/physics/2d/OneWayPlatform2DComponent.hpp"
#include "afire/ecs/components/physics/2d/PhysicsMaterial2DComponent.hpp"
#include "afire/ecs/components/physics/2d/TriggerVolume2DComponent.hpp"
#include "afire/ecs/components/rendering/ParallaxLayerComponent.hpp"
#include "afire/ecs/components/camera/ScreenShakeComponent.hpp"
#include "afire/ecs/components/gameplay/GameFlowTriggerComponent.hpp"
#include "afire/ecs/components/gameplay/GameStateComponent.hpp"
#include "afire/ecs/components/input/InputActionMapComponent.hpp"
#include "afire/ecs/components/input/PlayerInputComponent.hpp"
#include "afire/ecs/components/audio/SoundCueComponent.hpp"
#include "afire/audio/ProceduralSoundPresets.hpp"
#include "afire/ecs/components/lighting/PointLight2DComponent.hpp"
#include "afire/ecs/components/rendering/SpriteLighting2DComponent.hpp"
#include "afire/ecs/components/camera/Camera2DComponent.hpp"
#include "afire/ecs/components/camera/Camera2DRigComponent.hpp"
#include "afire/ecs/components/rendering/BlendModeComponent.hpp"
#include "afire/render/scene/SceneBlendMode.hpp"
#include <cstdio>

namespace Afire {

namespace {

constexpr std::uint32_t kPlayerAtlasRows = 1U;
constexpr float kBackgroundAnchorX = 20.0F;

Afire::SharedPtr<Afire::Texture2D> MakeSkyGradientTexture()
{
    constexpr std::uint32_t kW = 4U;
    constexpr std::uint32_t kH = 128U;
    Afire::Texture2D tex(Afire::Utf8String("PlatBgSky"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    for (std::uint32_t y = 0; y < kH; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(kH - 1U);
        const Afire::Vector3 top{0.10F, 0.16F, 0.42F};
        const Afire::Vector3 horizon{0.98F, 0.58F, 0.34F};
        const Afire::Vector3 rgb{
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
    tex.SetPixels(kW, kH, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::Texture2D> MakeHillSilhouetteTexture(const bool farLayer)
{
    constexpr std::uint32_t kW = 256U;
    constexpr std::uint32_t kH = 64U;
    Afire::Texture2D tex(Afire::Utf8String(farLayer ? "PlatBgMountains" : "PlatBgHills"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    const Afire::Vector3 hillRgb = farLayer ? Afire::Vector3{0.18F, 0.22F, 0.34F} : Afire::Vector3{0.12F, 0.34F, 0.28F};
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
    tex.SetPixels(kW, kH, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::Texture2D> MakeCloudTexture()
{
    constexpr std::uint32_t kN = 48U;
    Afire::Texture2D tex(Afire::Utf8String("PlatBgCloud"));
    Afire::Array<std::uint8_t> px;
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
    tex.SetPixels(kN, kN, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::Texture2D> MakeGoalFlagTexture()
{
    constexpr std::uint32_t kW = 24U;
    constexpr std::uint32_t kH = 40U;
    Afire::Texture2D tex(Afire::Utf8String("PlatGoalFlag"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(kW) * static_cast<std::size_t>(kH) * 4U);
    for (std::uint32_t y = 0; y < kH; ++y) {
        for (std::uint32_t x = 0; x < kW; ++x) {
            const float nx = static_cast<float>(x) / static_cast<float>(kW);
            const float ny = static_cast<float>(y) / static_cast<float>(kH);
            bool inside = false;
            Afire::Vector3 rgb{0.0F, 0.0F, 0.0F};
            if (nx < 0.12F && ny > 0.05F) {
                inside = true;
                rgb = {0.42F, 0.30F, 0.18F};
            } else if (nx >= 0.12F && ny > 0.55F) {
                const int stripe = static_cast<int>((nx - 0.12F) * 14.0F) % 2;
                inside = true;
                rgb = stripe == 0 ? Afire::Vector3{0.95F, 0.18F, 0.22F} : Afire::Vector3{0.98F, 0.96F, 0.92F};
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
    tex.SetPixels(kW, kH, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::Texture2D> MakeHudWhitePixelTexture()
{
    Afire::Texture2D tex(Afire::Utf8String("PlatHudWhitePixel"));
    Afire::Array<std::uint8_t> px;
    px.Resize(4U);
    px[0] = 255;
    px[1] = 255;
    px[2] = 255;
    px[3] = 255;
    tex.SetPixels(1U, 1U, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

Afire::SharedPtr<Afire::SoundClip> LoadPlatformerSfx(const char* bundledAssetPath)
{
    return TryLoadSoundClipFromBundledAsset(bundledAssetPath);
}

Afire::SharedPtr<Afire::SoundClip> LoadPlatformerBgm()
{
    Afire::SharedPtr<Afire::SoundClip> clip =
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

void Platformer2DDemo::SpawnBackgroundLayers(Afire::GameWorld& world)
{
    bgSkyTex = MakeSkyGradientTexture();
    bgMountainsTex = MakeHillSilhouetteTexture(true);
    bgHillsTex = MakeHillSilhouetteTexture(false);
    bgCloudTex = MakeCloudTexture();
    goalFlagTex = MakeGoalFlagTexture();
    world.Assets().RegisterTexture(bgSkyTex, "afire/plat/bg_sky");
    world.Assets().RegisterTexture(bgMountainsTex, "afire/plat/bg_mountains");
    world.Assets().RegisterTexture(bgHillsTex, "afire/plat/bg_hills");
    world.Assets().RegisterTexture(bgCloudTex, "afire/plat/bg_cloud");
    world.Assets().RegisterTexture(goalFlagTex, "afire/plat/goal_flag");

    bgSkyGo = world.Entities().Create();
    bgSkyGo->GetName() = Afire::Utf8String("PlatBgSky");
    bgSkyTr = bgSkyGo->AddComponent<Afire::TransformComponent>();
    bgSkyTr->SetTranslation({kBackgroundAnchorX, 4.2F, -0.45F});
    bgSkyTr->SetScale({120.0F, 22.0F, 1.0F});
    bgSkyGo->AddComponent<Afire::SpriteComponent>(
            bgSkyTex, Afire::Vector4{1.0F, 1.0F, 1.0F, 1.0F}, Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 1);
    {
        auto* parallax = bgSkyGo->AddComponent<Afire::ParallaxLayerComponent>();
        parallax->SetFactorX(0.04F);
    }
    roots.Track(bgSkyGo);

    bgMountainsGo = world.Entities().Create();
    bgMountainsGo->GetName() = Afire::Utf8String("PlatBgMountains");
    bgMountainsTr = bgMountainsGo->AddComponent<Afire::TransformComponent>();
    bgMountainsTr->SetTranslation({kBackgroundAnchorX, 1.35F, -0.35F});
    bgMountainsTr->SetScale({92.0F, 10.5F, 1.0F});
    bgMountainsGo->AddComponent<Afire::SpriteComponent>(
            bgMountainsTex,
            Afire::Vector4{0.88F, 0.90F, 0.98F, 0.92F},
            Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            2);
    {
        auto* parallax = bgMountainsGo->AddComponent<Afire::ParallaxLayerComponent>();
        parallax->SetFactorX(0.18F);
    }
    roots.Track(bgMountainsGo);

    bgHillsGo = world.Entities().Create();
    bgHillsGo->GetName() = Afire::Utf8String("PlatBgHills");
    bgHillsTr = bgHillsGo->AddComponent<Afire::TransformComponent>();
    bgHillsTr->SetTranslation({kBackgroundAnchorX, 0.55F, -0.25F});
    bgHillsTr->SetScale({88.0F, 8.5F, 1.0F});
    bgHillsGo->AddComponent<Afire::SpriteComponent>(
            bgHillsTex,
            Afire::Vector4{0.72F, 0.95F, 0.78F, 0.95F},
            Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            3);
    {
        auto* parallax = bgHillsGo->AddComponent<Afire::ParallaxLayerComponent>();
        parallax->SetFactorX(0.32F);
    }
    roots.Track(bgHillsGo);

    bgCloudGoA = world.Entities().Create();
    bgCloudGoA->GetName() = Afire::Utf8String("PlatBgCloudA");
    bgCloudTrA = bgCloudGoA->AddComponent<Afire::TransformComponent>();
    bgCloudTrA->SetTranslation({6.0F, 6.8F, -0.15F});
    bgCloudTrA->SetScale({7.5F, 3.2F, 1.0F});
    bgCloudGoA->AddComponent<Afire::SpriteComponent>(
            bgCloudTex, Afire::Vector4{1.0F, 1.0F, 1.0F, 0.82F}, Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 4);
    bgCloudGoA->AddComponent<Afire::BlendModeComponent>(Afire::SceneBlendMode::AlphaOver);
    {
        auto* parallax = bgCloudGoA->AddComponent<Afire::ParallaxLayerComponent>();
        parallax->SetFactorX(0.12F);
        parallax->SetDriftMode(Afire::ParallaxDriftMode::SineHorizontal);
        parallax->SetDriftAmplitude(0.35F);
        parallax->SetDriftFrequencyHz(0.22F);
    }
    roots.Track(bgCloudGoA);

    bgCloudGoB = world.Entities().Create();
    bgCloudGoB->GetName() = Afire::Utf8String("PlatBgCloudB");
    bgCloudTrB = bgCloudGoB->AddComponent<Afire::TransformComponent>();
    bgCloudTrB->SetTranslation({34.0F, 7.4F, -0.14F});
    bgCloudTrB->SetScale({9.0F, 3.8F, 1.0F});
    bgCloudGoB->AddComponent<Afire::SpriteComponent>(
            bgCloudTex, Afire::Vector4{1.0F, 1.0F, 1.0F, 0.74F}, Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F}, 5);
    bgCloudGoB->AddComponent<Afire::BlendModeComponent>(Afire::SceneBlendMode::AlphaOver);
    {
        auto* parallax = bgCloudGoB->AddComponent<Afire::ParallaxLayerComponent>();
        parallax->SetFactorX(0.10F);
        parallax->SetDriftMode(Afire::ParallaxDriftMode::SineHorizontal);
        parallax->SetDriftAmplitude(0.45F);
        parallax->SetDriftFrequencyHz(0.17F);
        parallax->SetDriftPhase(1.4F);
    }
    roots.Track(bgCloudGoB);

    goalGlowGo = world.Entities().Create();
    goalGlowGo->GetName() = Afire::Utf8String("PlatGoalGlow");
    goalGlowTr = goalGlowGo->AddComponent<Afire::TransformComponent>();
    goalGlowTr->SetTranslation({kGoalCenterX, kGoalCenterY + 0.35F, 0.02F});
    goalGlowTr->SetScale({1.6F, 1.6F, 1.0F});
    goalGlowGo->AddComponent<Afire::SpriteComponent>(
            hudWhiteTex,
            Afire::Vector4{1.0F, 0.88F, 0.35F, 0.18F},
            Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            15);
    goalGlowGo->AddComponent<Afire::BlendModeComponent>(Afire::SceneBlendMode::Additive);
    goalGlowGo->SetActive(false);
    roots.Track(goalGlowGo);

    goalFlagGo = world.Entities().Create();
    goalFlagGo->GetName() = Afire::Utf8String("PlatGoalFlag");
    goalFlagTr = goalFlagGo->AddComponent<Afire::TransformComponent>();
    goalFlagTr->SetTranslation({kGoalCenterX, kGoalCenterY + 0.95F, 0.03F});
    goalFlagTr->SetScale({1.35F, 2.1F, 1.0F});
    goalFlagGo->AddComponent<Afire::SpriteComponent>(
            goalFlagTex,
            Afire::Vector4{1.0F, 1.0F, 1.0F, 1.0F},
            Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            18);
    goalFlagGo->AddComponent<Afire::SpriteLighting2DComponent>(
            SpriteLighting2DMode::PulseEmission,
            Afire::Vector4{1.0F, 0.92F, 0.45F, 1.0F},
            Afire::Vector4{1.35F, 0.42F, 0.0F, 0.0F});
    roots.Track(goalFlagGo);
}

void Platformer2DDemo::WireParallaxLayers() noexcept
{
    auto wire = [&](Afire::GameObject* object) {
        if (object == nullptr) {
            return;
        }
        if (Afire::ParallaxLayerComponent* parallax = object->GetComponent<Afire::ParallaxLayerComponent>()) {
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
    const bool goalReached = gameState != nullptr && gameState->IsState(Afire::GameFlowState::Victory);
    goalPulse += deltaSeconds;
    const float pulse = 0.92F + 0.08F * std::sin(goalPulse * (goalReached ? 5.5F : 2.8F));
    if (goalGlowTr != nullptr) {
        const float glowScale = goalReached ? 2.2F : 1.6F;
        goalGlowTr->SetScale({glowScale * pulse, glowScale * pulse, 1.0F});
    }
    if (goalFlagTr != nullptr) {
        const float sway = std::sin(goalPulse * 3.4F) * 0.06F;
        goalFlagTr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitZ, sway));
        goalFlagTr->SetScale({1.35F * pulse, 2.1F * pulse, 1.0F});
    }
}

void Platformer2DDemo::RefreshStatusHud() noexcept
{
    const bool goalReached = gameState != nullptr && gameState->IsState(Afire::GameFlowState::Victory);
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

void Platformer2DDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context)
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
    levelSceneId = Afire::kInvalidSceneInstanceId;
    sceneTime = 0.0F;
    playerBaseScaleX = kPlayerHalfW * 2.0F;
    playerBaseScaleY = kPlayerHalfH * 2.0F;

    platformTilesTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("PlatTilesheet"));
    platformUsingKenneyTilesheet = TryLoadKenneySimplifiedPlatformerTilesheet(*platformTilesTex);
    if (!platformUsingKenneyTilesheet) {
        *platformTilesTex = Afire::Texture2D::CreateCheckerboard(
                256,
                32,
                Afire::Vector3{0.42F, 0.36F, 0.30F},
                Afire::Vector3{0.18F, 0.52F, 0.34F});
        platformTilesTex->GetName() = Afire::Utf8String("PlatCheckerFallback");
    }
    w.Assets().RegisterTexture(platformTilesTex, "afire/plat/kenney_simplified_tilesheet");

    playerAtlasTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("PlatPlayerAtlas"));
    if (!TryBuildKenneyPlayerAtlas(*playerAtlasTex, playerAtlasColumns)) {
        *playerAtlasTex = MakePlayerRunAtlasFallback();
        playerAtlasColumns = 5U;
    }
    w.Assets().RegisterTexture(playerAtlasTex, "afire/plat/player_atlas");

    {
        const Afire::DemoAssets::PlatformerEnemyAtlasResult enemyAtlas = BuildPlatformerEnemyAtlas();
        enemyAtlasTex = Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(enemyAtlas.texture));
        enemyAtlasColumns = enemyAtlas.columns;
        enemyIdleUv = SpriteAnimatorComponent::ComputeUniformGridUv(
                enemyAtlasColumns, 1U, 0U, enemyAtlasTex->GetWidth(), enemyAtlasTex->GetHeight());
        enemyAttackUv = enemyAtlasColumns >= 2U
                ? SpriteAnimatorComponent::ComputeUniformGridUv(
                          enemyAtlasColumns, 1U, 1U, enemyAtlasTex->GetWidth(), enemyAtlasTex->GetHeight())
                : enemyIdleUv;
        w.Assets().RegisterTexture(enemyAtlasTex, "afire/plat/enemy_atlas");
    }

    playerBulletTex = Afire::MakeShared<Afire::Texture2D>(MakePlayerBulletTextureFallback());
    enemyBulletTex = Afire::MakeShared<Afire::Texture2D>(MakeEnemyBulletTextureFallback());
    hudWhiteTex = MakeHudWhitePixelTexture();
    w.Assets().RegisterTexture(playerBulletTex, "afire/plat/player_bullet");
    w.Assets().RegisterTexture(enemyBulletTex, "afire/plat/enemy_bullet");
    w.Assets().RegisterTexture(hudWhiteTex, "afire/plat/hud_white");

    gemTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("PlatGem"));
    if (!TryLoadKenneyGemCollectible(*gemTex)) {
        *gemTex = MakeGemTextureFallback();
        gemTex->GetName() = Afire::Utf8String("PlatGemFallback");
    }
    w.Assets().RegisterTexture(gemTex, "afire/plat/gem_collectible");
    playerNormalTex = Afire::MakeShared<Afire::Texture2D>(
            Afire::Texture2D::CreateNormalAtlasForUniformGrid(
                    playerAtlasColumns,
                    kPlayerAtlasRows,
                    playerAtlasTex ? std::max(1U, playerAtlasTex->GetWidth() / std::max(1U, playerAtlasColumns)) : 32U,
                    playerAtlasTex ? std::max(1U, playerAtlasTex->GetHeight() / std::max(1U, kPlayerAtlasRows)) : 32U));
    playerNormalTex->GetName() = Afire::Utf8String("afire/plat/player_normal_atlas");
    w.Assets().RegisterTexture(playerNormalTex, "afire/plat/player_normal_atlas");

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
        if (Afire::SharedPtr<Afire::SoundClip> bgm = LoadPlatformerBgm()) {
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
        Afire::GameObject* go = w.Entities().Create();
        go->GetName() = Afire::Utf8String("Plat");
        Afire::TransformComponent* tr = go->AddComponent<Afire::TransformComponent>();
        tr->SetTranslation({cx, cy, 0.01F + 0.001F * static_cast<float>(i)});
        tr->SetScale({sx, sy, 1.0F});
        const Afire::Vector4 platTint =
                (i == 9) ? Afire::Vector4{1.0F, 0.52F, 0.22F, 1.0F} : Afire::Vector4{0.95F, 0.92F, 0.88F, 1.0F};
        go->AddComponent<Afire::SpriteComponent>(
                platformTilesTex,
                platTint,
                platformUsingKenneyTilesheet
                        ? KenneySimplifiedPlatformerTileUv(kPlatformTileNumbers[static_cast<std::size_t>(i)])
                        : Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
                40 + i);
        go->AddComponent<Afire::BoxCollider2DComponent>();
        if (i == 10) {
            go->AddComponent<Afire::PhysicsMaterial2DComponent>(0.08F, 0.05F);
        }
        if (i == 5 || i == 11) {
            go->AddComponent<Afire::OneWayPlatform2DComponent>();
        }
        if (i == 9) {
            Afire::GameObject* lava = w.Entities().Create();
            lava->GetName() = Afire::Utf8String("PlatLavaZone");
            lava->SetParent(go);
            Afire::TransformComponent* lavaTr = lava->AddComponent<Afire::TransformComponent>();
            lavaTr->SetTranslation({0.0F, sy * 0.48F, 0.025F});
            auto* lavaZone = lava->AddComponent<Afire::DamageZone2DComponent>();
            lavaZone->SetHalfExtents({sx * 0.46F, 0.22F});
            lavaZone->SetDamagePerSecond(Platformer2D::Config::kLavaDamagePerSecond);
            Afire::PhysicsQueryFilter2D hazardFilter{};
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
    playerObject->GetName() = Afire::Utf8String("Player");
    playerTr = playerObject->AddComponent<Afire::TransformComponent>();
    playerTr->SetScale({playerBaseScaleX, playerBaseScaleY, 1.0F});
    playerCharFsm = playerObject->AddComponent<Afire::Sprite2DCharacterAnimFsmComponent>();
    playerObject->AddComponent<Afire::SpriteComponent>(
            playerAtlasTex,
            Afire::Vector4{1.02F, 0.98F, 0.94F, 1.0F},
            SpriteAnimatorComponent::ComputeUniformGridUv(
                    playerAtlasColumns,
                    kPlayerAtlasRows,
                    0,
                    playerAtlasTex->GetWidth(),
                    playerAtlasTex->GetHeight()),
            500);
    if (auto* playerLit = playerObject->AddComponent<Afire::SpriteLighting2DComponent>(
                SpriteLighting2DMode::NormalMapped,
                Afire::Vector4{1.0F, 0.32F, 0.9F, 1.0F},
                Afire::Vector4{})) {
        playerLit->SetNormalMap(playerNormalTex);
    }
    Afire::GameObject* playerTorch = w.Entities().Create();
    playerTorch->GetName() = Afire::Utf8String("PlayerTorchLight");
    playerTorch->SetParent(playerObject);
    playerTorch->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 0.35F, 0.0F});
    if (auto* torchLight = playerTorch->AddComponent<Afire::PointLight2DComponent>(
                Afire::Vector3{1.0F, 0.88F, 0.72F}, 2.2F, 7.5F)) {
        torchLight->SetFlicker(true, 0.22F, 11.0F);
    }
    roots.Track(playerTorch);
    playerAnim = playerObject->AddComponent<Afire::SpriteAnimatorComponent>();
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
    playerObject->AddComponent<Afire::BoxCollider2DComponent>();
    playerRb = playerObject->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Dynamic, 1.0F);
    playerController = playerObject->AddComponent<Afire::CharacterController2DComponent>();
    playerController->SetMoveSpeed(Platformer2D::Config::kPlayerMoveSpeed);
    playerController->SetJumpSpeed(Platformer2D::Config::kPlayerJumpSpeed);
    playerMelee = playerObject->AddComponent<Afire::AnimationHitbox2DComponent>();
    playerMelee->SetClipIndex(2U);
    playerMelee->SetStartLocalFrame(0U);
    playerMelee->SetEndLocalFrame(0U);
    playerMelee->SetShape(Afire::AnimationHitbox2DShape::Arc);
    playerMelee->SetRadius(Platformer2D::Config::kMeleeHitRadius);
    playerMelee->SetArcHalfAngleRadians(Platformer2D::Config::kMeleeArcHalfAngleRadians);
    playerMelee->SetLocalOffset({Platformer2D::Config::kPlayerHalfW * 0.95F, 0.0F});
    playerMelee->SetDamagePerHit(1.0F);
    Afire::PhysicsQueryFilter2D meleeFilter{};
    meleeFilter.queryCategoryBits = Platformer2D::Config::kWeaponQueryCategoryBits;
    meleeFilter.queryMaskBits = Platformer2D::Config::kEnemyHurtboxCategoryBits;
    meleeFilter.hitSolids = false;
    meleeFilter.hitTriggers = true;
    playerMelee->SetQueryFilter(meleeFilter);
    playerHealth = playerObject->AddComponent<Afire::HealthComponent>(Platformer2D::Config::kPlayerMaxHealth);
    playerDamageable = playerObject->AddComponent<Afire::DamageableComponent>();
    Afire::GameObject* playerHurtboxGo = w.Entities().Create();
    playerHurtboxGo->GetName() = Afire::Utf8String("PlayerHurtbox");
    playerHurtboxGo->SetParent(playerObject);
    playerHurtboxGo->AddComponent<Afire::TransformComponent>();
    auto* playerHurtbox = playerHurtboxGo->AddComponent<Afire::Hurtbox2DComponent>();
    playerHurtbox->SetShape(Afire::Hurtbox2DShape::Box);
    playerHurtbox->SetHalfExtents({kPlayerHalfW, kPlayerHalfH});
    playerHurtbox->SetCategoryBits(Platformer2D::Config::kPlayerHurtboxCategoryBits);
    playerHurtbox->SetMaskBits(Afire::CollisionFilter2D::AllLayersMask());
    playerHurtboxGo->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Static, 0.0F);
    roots.Track(playerHurtboxGo);
    playerObject->AddComponent<Afire::SoundCueComponent>();
    auto* actionMap = playerObject->AddComponent<Afire::InputActionMapComponent>();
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
    playerInput = playerObject->AddComponent<Afire::PlayerInputComponent>();
    playerInput->SetActionMap(actionMap);
    roots.Track(playerObject);

    gameFlowGo = w.Entities().Create();
    gameFlowGo->GetName() = Afire::Utf8String("PlatGameFlow");
    gameState = gameFlowGo->AddComponent<Afire::GameStateComponent>(Afire::GameFlowState::Playing);
    gameFlow.Bind(gameState, &persistentData);
    gameState->SetOnTransition([this](Afire::GameFlowState, Afire::GameFlowState next, Afire::GameObject&) {
        if (next == Afire::GameFlowState::Victory) {
            gameFlow.SyncProgressFromGameplay(
                    gemsCollected, gemsTotal, enemySquad.GetDefeatedCount(), true);
            gameFlow.SaveProgressToDisk(GameSave::DefaultSlotPath().CStr());
        }
        if (next != Afire::GameFlowState::Victory) {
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
    goalTriggerGo->GetName() = Afire::Utf8String("PlatGoalTrigger");
    Afire::TransformComponent* goalTriggerTr = goalTriggerGo->AddComponent<Afire::TransformComponent>();
    goalTriggerTr->SetTranslation({kGoalCenterX, kGoalCenterY, 0.0F});
    goalTriggerGo->AddComponent<Afire::TriggerVolume2DComponent>(
            Afire::TriggerVolume2DShape::Box,
            Afire::Vector2{kGoalHalfW, kGoalHalfH});
    auto* goalFlow = goalTriggerGo->AddComponent<Afire::GameFlowTriggerComponent>();
    goalFlow->SetSource(Afire::GameFlowTriggerSource::TriggerEnter);
    goalFlow->SetTargetState(Afire::GameFlowState::Victory);
    goalFlow->SetInstigatorNameFilter("Player");
    goalFlow->SetStateOwner(gameFlowGo);
    roots.Track(goalTriggerGo);

    for (int gi = 0; gi < kGemCount; ++gi) {
        Afire::GameObject* gem = w.Entities().Create();
        gem->GetName() = Afire::Utf8String("PlatGem");
        Afire::TransformComponent* gtr = gem->AddComponent<Afire::TransformComponent>();
        gtr->SetTranslation(
                {kGemSpawns[static_cast<std::size_t>(gi)][0],
                 kGemSpawns[static_cast<std::size_t>(gi)][1],
                 0.05F + 0.0003F * static_cast<float>(gi)});
        gtr->SetScale({kGemDrawScale, kGemDrawScale, 1.0F});
        gem->AddComponent<Afire::SpriteComponent>(
                gemTex,
                Afire::Vector4{1.0F, 1.0F, 1.0F, 1.0F},
                Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
                620 + gi);
        gem->AddComponent<Afire::TriggerVolume2DComponent>(
                Afire::TriggerVolume2DShape::Circle,
                Afire::Vector2{0.5F, 0.5F},
                Afire::Vector2::Zero);
        auto* trigger = gem->GetComponent<Afire::TriggerVolume2DComponent>();
        if (trigger != nullptr) {
            trigger->SetRadius(0.55F);
        }
        auto* pickup = gem->AddComponent<Afire::PickupComponent>();
        pickup->SetItemId("gem");
        pickup->SetOnCollected([this, gem](Afire::GameObject& /*collector*/, const char*, int) {
            if (gem != nullptr) {
                if (Afire::TransformComponent* gtrLocal = gem->GetComponent<Afire::TransformComponent>()) {
                    const Afire::Vector3 gpos = gtrLocal->GetLocalTransform().translation;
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
        Afire::Platformer2D::EnemySquad::Enemy& enemy = enemySquad.Enemies()[ei];
        Afire::GameObject* enemyGo = enemy.TryResolve(w);
        if (enemyGo == nullptr) {
            continue;
        }
        if (Afire::HealthComponent* hp = enemyGo->GetComponent<Afire::HealthComponent>()) {
            hp->SetOnDeath([this](Afire::GameObject& self, Afire::GameObject* /*killer*/) {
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
            Afire::Utf8String("PlatPlayerBullet"),
            roots);
    enemyBullets.Initialize(
            w,
            enemyBulletTex,
            Platformer2D::Config::kMaxEnemyBullets,
            760,
            Afire::Utf8String("PlatEnemyBullet"),
            roots);
    enemyBullets.SetTargetHitHandler(
            [this](Platformer2D::BulletPool::Slot& /*slot*/,
                   Afire::GameObject& victim,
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

    Afire::GameObject* playerSpawnGo = w.Entities().Create();
    playerSpawnGo->GetName() = Afire::Utf8String("PlatPlayerSpawn");
    Afire::TransformComponent* playerSpawnTr = playerSpawnGo->AddComponent<Afire::TransformComponent>();
    playerSpawnTr->SetTranslation(
            {Platformer2D::Config::kPlayerSpawnX, kGroundSurfaceY + kPlayerHalfH, 0.04F});
    auto* playerSpawnMarker = playerSpawnGo->AddComponent<Afire::SpawnPoint2DComponent>();
    playerSpawnMarker->SetSpawnName("Player");
    playerSpawnMarker->SetUseTransformFacing(false);
    playerSpawnMarker->SetFacingRadians(0.0F);
    roots.Track(playerSpawnGo);

    const Afire::SceneSpawnPose2D spawnPose = Afire::FindSpawnPoint2D(w, "Player");
    playerSpawnPosition = spawnPose.found ? spawnPose.position
                                          : Afire::Vector3{
                                                    Platformer2D::Config::kPlayerSpawnX,
                                                    kGroundSurfaceY + kPlayerHalfH,
                                                    0.04F};
    RespawnPlayerAtSpawn();
    healthHud.SetHealth(Platformer2D::Config::kPlayerMaxHealth, Platformer2D::Config::kPlayerMaxHealth);

    Afire::GameObject* cameraBoundsGo = w.Entities().Create();
    cameraBoundsGo->GetName() = Afire::Utf8String("PlatCameraBounds");
    Afire::TransformComponent* cameraBoundsTr = cameraBoundsGo->AddComponent<Afire::TransformComponent>();
    cameraBoundsTr->SetTranslation(
            {Platformer2D::Config::kCameraBoundsCenterX, Platformer2D::Config::kCameraBoundsCenterY, 0.0F});
    auto* levelCameraBounds = cameraBoundsGo->AddComponent<Afire::CameraBounds2DComponent>();
    levelCameraBounds->SetHalfExtents(
            {Platformer2D::Config::kCameraBoundsHalfW, Platformer2D::Config::kCameraBoundsHalfH});
    roots.Track(cameraBoundsGo);

    mainCameraGo = w.Entities().Create();
    mainCameraGo->GetName() = Afire::Utf8String("MainCamera");
    roots.Track(mainCameraGo);
    Afire::TransformComponent* camTr = mainCameraGo->AddComponent<Afire::TransformComponent>();
    camTr->SetTranslation(
            {playerSpawnPosition.x, playerSpawnPosition.y + 1.2F, 0.0F});
    Afire::Camera2DComponent* cam = mainCameraGo->AddComponent<Afire::Camera2DComponent>();
    cam->SetHalfExtentY(8.5F);
    cam->SetPriority(100);
    cameraRig = mainCameraGo->AddComponent<Afire::Camera2DRigComponent>();
    cameraRig->SetMode(Afire::Camera2DRigMode::BoundedFollow);
    cameraRig->SetTarget(playerObject);
    cameraRig->SetTargetOffset({0.0F, 1.48F, 0.0F});
    cameraRig->SetFollowSmoothRate(7.5F);
    cameraRig->SetUseBounds(true);
    cameraShake = mainCameraGo->AddComponent<Afire::ScreenShakeComponent>();
    WireParallaxLayers();

    physics.GetQueries2D().RebuildStatics(w);

    helpHud.Mount(w, "2D platformer", DemoHelpHud::Style::DarkOnBright);
    helpHud.SetScreenOffset(Afire::DemoHud::kScreenMargin, 58.0F);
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
        playerRb->SetVelocity(Afire::Vector2::Zero);
    }
}

void Platformer2DDemo::Unload(Afire::GameWorld& w)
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
    if (sceneManager != nullptr && levelSceneId != Afire::kInvalidSceneInstanceId) {
        sceneManager->UnloadScene(levelSceneId);
        levelSceneId = Afire::kInvalidSceneInstanceId;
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
        const Afire::FrameTiming& timing,
        Afire::IEngineContext& context,
        Afire::GameWorld& world)
{
    // Canonical 2D frame (AfireDemo): this hook runs before Game::OnUpdate → RunDefaultSlice.
    // (1) Input + rules that must precede component OnUpdate / physics.
    // (2) world.Physics(physics).Simulate2D + world.Simulation().RunGameplaySlice().
    // (3) Rules that consume physics (projectiles, pickups, HUD).
    // Components, VFX, and audio cues pump in RunDefaultSlice — do not call ProcessVfx here.
    engineContext = &context;
    sceneTime += timing.deltaTimeSeconds;
    const float dt = timing.deltaTimeSeconds;
    const Platformer2D::BulletProfile playerBulletProfile = MakePlayerBulletProfile();
    const Platformer2D::BulletProfile enemyBulletProfile = MakeEnemyBulletProfile();
    const bool gameplayActive = gameState == nullptr || gameState->IsState(Afire::GameFlowState::Playing);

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
            const Afire::Vector3 jp = playerTr->GetLocalTransform().translation;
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
        const Afire::Vector3 p = playerTr->GetLocalTransform().translation;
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
                gameState->RequestState(Afire::GameFlowState::Playing);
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
                gameState->RequestState(Afire::GameFlowState::Playing);
            }
            if (goalGlowGo != nullptr) {
                goalGlowGo->SetActive(false);
            }
        }

        for (std::size_t gi = 0; gi < gemObjects.GetSize(); ++gi) {
            Afire::GameObject* gem = gemObjects[gi];
            if (gem == nullptr || !gem->IsActiveInHierarchy()) {
                continue;
            }
            Afire::TransformComponent* gtr = gem->GetComponent<Afire::TransformComponent>();
            if (gtr == nullptr) {
                continue;
            }
            const float bob = std::sin(sceneTime * 4.2F + static_cast<float>(gi) * 0.73F) * 0.08F;
            const float spin = std::sin(sceneTime * 2.6F + static_cast<float>(gi) * 0.41F) * 0.04F;
            const float pulse = kGemDrawScale * (0.96F + 0.08F * std::sin(sceneTime * 5.5F + static_cast<float>(gi)));
            const Afire::Vector2 base = gemBasePositions[gi];
            gtr->SetTranslation({base.x, base.y + bob, 0.05F + 0.0003F * static_cast<float>(gi)});
            gtr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitZ, spin));
            gtr->SetScale({pulse, pulse, 1.0F});
        }

        UpdateGoalPresentation(dt);
        RefreshStatusHud();
    }

    enemySquad.FlushPendingDestroys(world);

    if (mainCameraGo != nullptr) {
        if (Afire::Camera2DComponent* cam = mainCameraGo->GetComponent<Afire::Camera2DComponent>()) {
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

void Platformer2DDemo::Render(Afire::Scene& /*scene*/, Afire::GameWorld& world, Afire::IEngineContext& context)
{
    // ECS camera + lit submit via world.Rendering() (see 04-engine-loop.md).
    Afire::LitSceneSubmitOptions litOptions{};
    litOptions.WithDirectionalLight(
                    Afire::Vector3{0.62F, 0.48F, 0.62F}.Normalized(),
                    Afire::Vector3{1.0F, 0.94F, 0.88F},
                    1.05F)
            .WithAmbient(Afire::Vector3{0.22F, 0.28F, 0.38F})
            .WithParticles(true, {}, {})
            .WithSceneTime(sceneTime);
    (void)world.Rendering().SubmitLitWithCamera(context, litOptions);

    Afire::SceneRenderParams* sceneParams = nullptr;
    if (context.TryGetMutableSceneRenderParams(sceneParams) && sceneParams != nullptr) {
        helpHud.PatchSceneRenderParams(*sceneParams, world);
    }
}

}  // namespace Afire
