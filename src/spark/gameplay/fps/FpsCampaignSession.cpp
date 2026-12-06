#include "spark/gameplay/fps/FpsCampaignSession.hpp"

#include "spark/demo/ShellDemoSceneUtil.hpp"
#include "spark/engine/IEngineContext.hpp"
#include "spark/engine/IInput.hpp"
#include "spark/physics/PhysicsSubsystem.hpp"
#include "spark/ui/runtime/UiScene.hpp"
#include "spark/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/scene/assets/ScenePathResolver.hpp"
#include "spark/scene/core/spawn/SceneSpawn.hpp"
#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "spark/ecs/components/gameplay/WeaponLoadout3DComponent.hpp"
#include "spark/ecs/components/world/LastCheckpoint3DComponent.hpp"
#include "spark/ecs/components/world/LevelPortalComponent.hpp"
#include "spark/scene/level/LevelPortal.hpp"
#include "spark/scene/submit/LitSceneSubmitOptions.hpp"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <format>

namespace Spark {

namespace {

constexpr const char* kOutdoorMapPath = "scenes/fps_outdoor.sparkscene";
constexpr float kMuzzleFlashDecay = 14.0F;
constexpr float kHitFlashDecay = 11.0F;

}  // namespace

void FpsCampaignSession::ConfigurePhysics() noexcept {
    PhysicsWorld3DSettings& settings = physics.GetWorld3D().GetSettings();
    settings.gravityY = -18.0F;
    settings.resolveIterations = 10;
    settings.substeps = 2;
    settings.fixedSimulationTimestep = 1.0F / 60.0F;
    settings.maxFixedSimulationStepsPerFrame = 6;
    physics.GetWorld3D().ResetFixedStepAccumulator();
    CharacterController3DSettings& ccSettings = physics.GetCharacterController3D().GetSettings();
    ccSettings.gravityY = settings.gravityY;
    ccSettings.maxFallSpeed = settings.maxFallSpeed;
    ccSettings.broadPhaseCellSize = physics.GetWorld3D().GetBroadPhaseCellSize();
    physics.GetQueries3D().SetCellWorldSize(physics.GetWorld3D().GetBroadPhaseCellSize());
}

void FpsCampaignSession::FinalizeMapInstance(const SceneInstanceId instanceId) noexcept {
    if (sceneManager == nullptr || instanceId == kInvalidSceneInstanceId) {
        return;
    }
    if (instanceId == physicsFinalizedInstance) {
        return;
    }
    mapRuntime.FinalizeLoadedMap(sceneManager->GetWorld(), physics, instanceId, sceneManager.Get());
    physicsFinalizedInstance = instanceId;
}

void FpsCampaignSession::SyncMapInstanceFromDirector() noexcept {
    const SceneInstanceId directorId = levelDirector.GetActiveSceneInstance();
    if (directorId != kInvalidSceneInstanceId) {
        mapInstanceId = directorId;
        presentation = levelDirector.GetActiveLevel();
    }
}

SceneInstanceId FpsCampaignSession::LoadMapAbsolute(
        const char* absoluteScenePath,
        const Utf8String& logicalPath) {
    if (sceneManager == nullptr || absoluteScenePath == nullptr) {
        return kInvalidSceneInstanceId;
    }
    physicsFinalizedInstance = kInvalidSceneInstanceId;
    SceneLoadOptions options{};
    options.additive = false;
    options.assetsRoot = ScenePathResolver::AssetsRoot();
    const SceneInstanceId loaded = sceneManager->LoadSceneFromFile(absoluteScenePath, options);
    if (loaded == kInvalidSceneInstanceId) {
        return kInvalidSceneInstanceId;
    }
    mapInstanceId = loaded;
    presentation = LevelTransitionSpec::FromSceneAssetPath(logicalPath);
    presentation.scenePath = logicalPath;
    mapRuntime.ApplyPresentationFromMap(sceneManager->GetWorld(), loaded, presentation);
    levelDirector.AdoptLoadedLevel(presentation, loaded);
    FinalizeMapInstance(loaded);
    return loaded;
}

void FpsCampaignSession::EnsureActiveMapLoaded(GameWorld& world) {
    (void)world;
    if (sceneManager == nullptr || !levelDirector.IsIdle()) {
        return;
    }
    if (mapInstanceId != kInvalidSceneInstanceId && sceneManager->IsSceneReady(mapInstanceId)) {
        mapLoadFailed = false;
        return;
    }
    const Utf8String absolute = ScenePathResolver::ResolveReadablePath(kOutdoorMapPath);
    if (absolute.IsEmpty() || !ScenePathResolver::FileExists(absolute.CStr())) {
        mapLoadFailed = true;
        mapInstanceId = kInvalidSceneInstanceId;
        return;
    }
    if (LoadMapAbsolute(absolute.CStr(), Utf8String(kOutdoorMapPath)) != kInvalidSceneInstanceId) {
        mapLoadFailed = false;
        TeleportPlayerToSpawn("Player");
    } else {
        mapLoadFailed = true;
    }
}

void FpsCampaignSession::TeleportPlayerToSpawn(const char* spawnName) noexcept {
    if (sceneManager == nullptr) {
        return;
    }
    const SceneSpawnPose pose = FindSpawnPoint(sceneManager->GetWorld(), spawnName);
    if (pose.found) {
        player.Teleport(pose.position, pose.rotation);
    }
}

SceneInstanceId FpsCampaignSession::ActiveMapInstance() const noexcept {
    if (sceneManager == nullptr || mapInstanceId == kInvalidSceneInstanceId) {
        return kInvalidSceneInstanceId;
    }
    if (!sceneManager->IsSceneReady(mapInstanceId)) {
        return kInvalidSceneInstanceId;
    }
    return mapInstanceId;
}

void FpsCampaignSession::LoadBootOrSavedMap(GameWorld& world) {
    (void)world;
    Utf8String mapPath = Utf8String(kOutdoorMapPath);
    Utf8String spawnName = Utf8String("Player");
    const bool loadedSave = checkpoint.TryLoadFromDisk();
    if (loadedSave && !checkpoint.mapPath.IsEmpty()) {
        mapPath = checkpoint.mapPath;
        spawnName = checkpoint.spawnName;
    }

    Utf8String absolute = ScenePathResolver::ResolveReadablePath(mapPath.CStr());
    if (absolute.IsEmpty() || !ScenePathResolver::FileExists(absolute.CStr())) {
        mapPath = Utf8String(kOutdoorMapPath);
        absolute = ScenePathResolver::ResolveReadablePath(mapPath.CStr());
    }

    mapLoadFailed = false;
    const SceneInstanceId loaded = LoadMapAbsolute(absolute.CStr(), mapPath);
    if (loaded == kInvalidSceneInstanceId) {
        mapLoadFailed = true;
        mapInstanceId = kInvalidSceneInstanceId;
        helpDetailLine = Utf8String("Map load failed — check assets path (outdoor)");
        return;
    }

    if (loadedSave) {
        player.Teleport(checkpoint.feetPosition, checkpoint.feetRotation);
        if (HitscanWeapon3DComponent* weapon = player.GetWeapon()) {
            weapon->RestoreAmmoState(checkpoint.ammoInMag, checkpoint.ammoReserve);
        }
    } else {
        TeleportPlayerToSpawn(spawnName.CStr());
        if (HitscanWeapon3DComponent* weapon = player.GetWeapon()) {
            weapon->ResetAmmoFromCapacity();
        }
    }
}

void FpsCampaignSession::SpawnWeaponFeedback(
        GameWorld& world,
        const Vector3& eye,
        const Vector3& forward,
        const Vector3& impactWorld) {
    const Vector3 muzzle = eye + forward.Normalized() * 0.55F;
    world.GetVfxSubsystem().Queue("muzzle_flash", muzzle);
    if (impactWorld.LengthSquared() > 1.0e-8F) {
        world.GetVfxSubsystem().Queue("impact", impactWorld);
        hitFlashAlpha = 0.55F;
    }
    muzzleFlashAlpha = 1.0F;
    world.Simulation().ProcessVfx();
}

void FpsCampaignSession::Start(GameWorld& world, IEngineContext& context) {
    sceneManager = MakeUnique<SceneManager>(world);
    levelDirector.Reset();
    levelDirector.Bind(*sceneManager, world);
    levelDirector.SetFadeDurations(0.45F, 0.4F);
    levelDirector.SetTeleportPlayerCallback([this](const SceneSpawnPose& pose) {
        if (pose.found) {
            player.Teleport(pose.position, pose.rotation);
        }
        SyncMapInstanceFromDirector();
        if (sceneManager != nullptr) {
            mapRuntime.ApplyPresentationFromMap(sceneManager->GetWorld(), mapInstanceId, presentation);
        }
        FinalizeMapInstance(mapInstanceId);
    });

    physics = PhysicsSubsystem{};
    ConfigurePhysics();
    player.SpawnPersistent(world);

    LoadBootOrSavedMap(world);
    EnsureActiveMapLoaded(world);

    if (Scene* scene = context.TryGetScene()) {
        if (HitscanWeapon3DComponent* weapon = player.GetWeapon()) {
            weapon->BindScene(*scene, physics.GetQueries3D());
        }
    }

    helpHud.Mount(world, "FPS campaign");
    helpHud.SetControlHints(
            "WASD · V fly/char · LMB fire · R reload · Q swap · E use · F5 save · portals · F1 capture");
    MountUiFont(world);
    context.GetInput().SetCursorCaptured(true);
    UpdateHelpDetail();
}

void FpsCampaignSession::Shutdown(GameWorld& world) {
    helpHud.Unmount(world);
    player.Destroy(world);
    world.GetVfxSubsystem().Shutdown(world);
    if (sceneManager != nullptr) {
        sceneManager->UnloadAllScenes();
    }
    sceneManager.Reset();
    levelDirector.Reset();
    physics = PhysicsSubsystem{};
    mapInstanceId = kInvalidSceneInstanceId;
    physicsFinalizedInstance = kInvalidSceneInstanceId;
}

void FpsCampaignSession::PollPortals(GameWorld& world) noexcept {
    if (!levelDirector.IsIdle()) {
        return;
    }
    GameObject* playerObject = player.GetObject();
    if (playerObject == nullptr) {
        return;
    }
    const SceneInstanceId mapInstance = ActiveMapInstance();
    if (mapInstance == kInvalidSceneInstanceId) {
        return;
    }
    world.Entities().ForEach([&](GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != mapInstance) {
            return;
        }
        const LevelPortal portal = LevelPortal::TryResolve(*object);
        if (!portal.IsValid()) {
            return;
        }
        float proximityRadius = 2.8F;
        if (const auto* portalComponent = object->GetComponent<LevelPortalComponent>()) {
            proximityRadius = portalComponent->GetProximityRadiusM();
        }
        bool inside = false;
        auto* trigger = object->GetComponent<TriggerVolume3DComponent>();
        if (player.GetLocomotion().GetMode() == FpsPlayerLocomotion::Mode::CharacterController
            && trigger != nullptr) {
            inside = trigger->IsOverlapping(*playerObject);
        } else {
            const TransformComponent* tr = object->GetComponent<TransformComponent>();
            if (tr != nullptr) {
                const Vector3 delta = tr->GetLocalTransform().translation - player.GetLocomotion().GetEyePosition();
                const float radiusSq = proximityRadius * proximityRadius;
                inside = delta.LengthSquared() < radiusSq;
            }
        }
        if (!inside) {
            return;
        }
        presentation = portal.MakeTransitionSpec();
        levelDirector.Request(presentation);
    });
}

void FpsCampaignSession::TryCheckpointSave(IInput& input, GameWorld& world) noexcept {
    (void)world;
    if (!input.IsKeyPressedThisFrame(GLFW_KEY_F5)) {
        return;
    }
    if (player.GetObject() != nullptr && player.GetObject()->GetComponent<TransformComponent>() != nullptr) {
        const TransformComponent* tr = player.GetObject()->GetComponent<TransformComponent>();
        checkpoint.feetPosition = tr->GetLocalTransform().translation;
        checkpoint.feetRotation = tr->GetLocalTransform().rotation;
    }
    checkpoint.mapPath = presentation.scenePath;
    if (checkpoint.mapPath.IsEmpty()) {
        checkpoint.mapPath = Utf8String(kOutdoorMapPath);
    }
    checkpoint.spawnName = presentation.spawnPointName;
    if (HitscanWeapon3DComponent* weapon = player.GetWeapon()) {
        checkpoint.ammoInMag = weapon->GetAmmoInMag();
        checkpoint.ammoReserve = weapon->GetAmmoReserve();
    }
    GameObject* playerObject = player.GetObject();
    if (playerObject != nullptr) {
    if (LastCheckpoint3DComponent* lastCp = playerObject->GetComponent<LastCheckpoint3DComponent>()) {
        if (!lastCp->GetCheckpointName().IsEmpty()) {
            checkpoint.spawnName = lastCp->GetCheckpointName();
        }
        if (!lastCp->GetMapPath().IsEmpty()) {
            checkpoint.mapPath = lastCp->GetMapPath();
        }
    }
    }
    checkpoint.TrySaveToDisk();
    lastShotLabel = Utf8String("(saved)");
}

void FpsCampaignSession::UpdateHelpDetail() noexcept {
    const char* mode =
            player.GetLocomotion().GetMode() == FpsPlayerLocomotion::Mode::Fly ? "fly" : "character";
    const SceneLoadProgress progress = levelDirector.GetLoadProgress();
    const char* mapWarning = mapLoadFailed ? " | MAP LOAD FAILED" : "";
    helpDetailLine = Utf8String(
            std::format(
                    "{} | {} | ammo {}/{} | encounter {} | load {:.0f}% | {} {}",
                    mode,
                    presentation.scenePath.CStr(),
                    player.GetWeapon() != nullptr ? player.GetWeapon()->GetAmmoInMag() : 0,
                    player.GetWeapon() != nullptr ? player.GetWeapon()->GetAmmoReserve() : 0,
                    encounters.GetStatusLine().CStr(),
                    progress.normalized * 100.0F,
                    lastShotLabel.CStr(),
                    mapWarning)
                    .c_str());
    helpHud.SetDetail(helpDetailLine.CStr());
}

void FpsCampaignSession::TickSimulation(
        const FrameTiming& timing,
        IEngineContext& context,
        GameWorld& world,
        Scene& scene) {
    IInput& input = context.GetInput();
    sceneTimeSeconds += timing.deltaTimeSeconds;
    muzzleFlashAlpha = std::max(0.0F, muzzleFlashAlpha - timing.deltaTimeSeconds * kMuzzleFlashDecay);
    hitFlashAlpha = std::max(0.0F, hitFlashAlpha - timing.deltaTimeSeconds * kHitFlashDecay);

    if (input.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
        input.SetCursorCaptured(!input.IsCursorCaptured());
    }

    const float moveDelta = levelDirector.IsBlockingInput() ? 0.0F : timing.deltaTimeSeconds;
    if (!levelDirector.IsBlockingInput()) {
        FpsPlayerLocomotion& locomotion = player.GetLocomotion();
        locomotion.Simulate(input, moveDelta);
        if (locomotion.GetMode() == FpsPlayerLocomotion::Mode::Fly) {
            locomotion.SnapTransformFromFly();
        } else {
            locomotion.SyncEyeFromFeet();
        }
        if (input.IsKeyPressedThisFrame(GLFW_KEY_Q)) {
            GameObject* playerObject = player.GetObject();
            if (playerObject != nullptr) {
                if (HitscanWeapon3DComponent* weapon = player.GetWeapon()) {
                    if (WeaponLoadout3DComponent* loadout = playerObject->GetComponent<WeaponLoadout3DComponent>()) {
                        loadout->TryCycleNext(*weapon);
                    }
                }
            }
        }
        GameObject* fireInstigator = player.GetObject();
        if (HitscanWeapon3DComponent* weapon = player.GetWeapon()) {
            weapon->TickReloadInput(input, moveDelta);
            if (fireInstigator != nullptr && input.IsMouseButtonPressedThisFrame(0)) {
                Vector3 impactWorld{Vector3::Zero};
                const bool fired = weapon->TryFire(
                        world,
                        fireInstigator,
                        locomotion.GetEyePosition(),
                        locomotion.GetForward(),
                        lastShotLabel,
                        &impactWorld);
                if (fired) {
                    SpawnWeaponFeedback(world, locomotion.GetEyePosition(), locomotion.GetForward(), impactWorld);
                }
            }
        }
        PollPortals(world);
        TryCheckpointSave(input, world);
    }

    levelDirector.Tick(timing.deltaTimeSeconds);
    if (sceneManager != nullptr) {
        sceneManager->Pump();
    }
    SyncMapInstanceFromDirector();
    if (mapInstanceId != kInvalidSceneInstanceId && sceneManager != nullptr
        && sceneManager->IsSceneReady(mapInstanceId) && physicsFinalizedInstance != mapInstanceId) {
        FinalizeMapInstance(mapInstanceId);
    }
    EnsureActiveMapLoaded(world);

    const SceneInstanceId encounterMap = ActiveMapInstance();
    encounters.Tick(world, encounterMap, player.GetObject());
    world.Physics(physics).SimulateAll3D(timing);

    UpdateHelpDetail();
    helpHud.Update(timing, context);
}

void FpsCampaignSession::SubmitFrame(Scene& scene, GameWorld& world, IEngineContext& context) {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
    const Matrix4 proj = Matrix4::PerspectiveVulkan(DegreesToRadians(70.0F), aspect, 0.08F, 280.0F);
    const Matrix4 view = player.GetLocomotion().ViewMatrix();
    const Matrix4 viewProj = proj * view;

    const SceneInstanceId renderInstance = ActiveMapInstance();
    LitSceneSubmitOptions opts{};
    opts.WithDirectionalLight(
                    Vector3{0.32F, 0.9F, 0.28F}.Normalized(),
                    {1.0F, 0.97F, 0.9F},
                    0.92F)
            .WithAmbient({0.08F, 0.1F, 0.13F})
            .WithSceneForCulling(&scene)
            .WithActiveSceneInstance(renderInstance, true)
            .WithSceneTime(sceneTimeSeconds);
    presentation.ApplyToLitSubmit(opts);

    SceneRenderParams params{};
    world.Rendering().FillLit(
            context,
            viewProj,
            player.GetLocomotion().GetEyePosition(),
            opts,
            params);
    PaintUiCanvases(world, params, fbW, fbH);
    helpHud.PatchSceneRenderParams(params, world);

    const float fadeAlpha = levelDirector.GetFadeOverlayAlpha();
    if (fadeAlpha > 0.001F && fbW > 0 && fbH > 0) {
        ScreenRectDraw fade{};
        fade.x = 0.0F;
        fade.y = 0.0F;
        fade.width = static_cast<float>(fbW);
        fade.height = static_cast<float>(fbH);
        fade.color = Vector3::Zero;
        fade.alpha = fadeAlpha;
        fade.paintOrder = 0xFFFFFF00U;
        params.screenOverlayRects.PushBack(fade);
    }

    if (muzzleFlashAlpha > 0.01F && fbW > 0 && fbH > 0) {
        const float pad = static_cast<float>(std::min(fbW, fbH)) * 0.22F;
        ScreenRectDraw flash{};
        flash.x = static_cast<float>(fbW) * 0.5F - pad * 0.5F;
        flash.y = static_cast<float>(fbH) * 0.5F - pad * 0.5F;
        flash.width = pad;
        flash.height = pad;
        flash.color = {1.0F, 0.86F, 0.55F};
        flash.alpha = muzzleFlashAlpha * 0.35F;
        flash.paintOrder = 0xFFFFFE00U;
        params.screenOverlayRects.PushBack(flash);
    }

    if (hitFlashAlpha > 0.01F && fbW > 0 && fbH > 0) {
        ScreenRectDraw hit{};
        hit.x = 0.0F;
        hit.y = 0.0F;
        hit.width = static_cast<float>(fbW);
        hit.height = static_cast<float>(fbH);
        hit.color = {1.0F, 0.35F, 0.12F};
        hit.alpha = hitFlashAlpha * 0.18F;
        hit.paintOrder = 0xFFFFFD00U;
        params.screenOverlayRects.PushBack(hit);
    }

    context.SetSceneRenderParams(params);
}

}  // namespace Spark