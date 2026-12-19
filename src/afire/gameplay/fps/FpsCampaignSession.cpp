#include "afire/gameplay/fps/FpsCampaignSession.hpp"

#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/IInput.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/ui/runtime/UiScene.hpp"
#include "afire/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/scene/assets/ScenePathResolver.hpp"
#include "afire/scene/core/spawn/SceneSpawn.hpp"
#include "afire/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "afire/ecs/components/gameplay/InteractableComponent.hpp"
#include "afire/ecs/components/gameplay/Usable3DComponent.hpp"
#include "afire/ecs/components/gameplay/WeaponLoadout3DComponent.hpp"
#include "afire/ecs/components/world/LastCheckpoint3DComponent.hpp"
#include "afire/ecs/components/world/LevelPortalComponent.hpp"
#include "afire/ecs/components/world/ObjectiveMarkerComponent.hpp"
#include "afire/scene/level/LevelPortal.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstring>
#include <format>

namespace Afire {

namespace {

constexpr const char* kOutdoorMapPath = "scenes/fps_outdoor.afirescene";
constexpr const char* kReachBunkerObjectiveId = "reach_bunker";
constexpr float kMuzzleFlashDecay = 14.0F;
constexpr float kHitFlashDecay = 11.0F;

bool Utf8Contains(const Utf8String& haystack, const char* needle) noexcept {
    if (needle == nullptr || needle[0] == '\0') {
        return false;
    }
    return std::strstr(haystack.CStr(), needle) != nullptr;
}

bool ArrayContainsVisitor(const Array<GameObject*>& visitors, const GameObject* object) noexcept {
    for (std::size_t i = 0; i < visitors.GetSize(); ++i) {
        if (visitors[i] == object) {
            return true;
        }
    }
    return false;
}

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

void FpsCampaignSession::BindRequireInteractPortals(
        GameWorld& world,
        const SceneInstanceId instanceId) noexcept {
    world.Entities().ForEach([&](GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != instanceId) {
            return;
        }
        LevelPortalComponent* portalComponent = object->GetComponent<LevelPortalComponent>();
        InteractableComponent* interactable = object->GetComponent<InteractableComponent>();
        if (portalComponent == nullptr || interactable == nullptr || !portalComponent->GetRequireInteract()) {
            return;
        }
        GameObject* portalOwner = object;
        interactable->SetOnInteract([this, portalOwner](GameObject& /*instigator*/) {
            if (!levelDirector.IsIdle() || portalOwner == nullptr) {
                return;
            }
            const LevelPortal portal = LevelPortal::TryResolve(*portalOwner);
            if (!portal.IsValid()) {
                return;
            }
            RequestLevelTransition(portal.MakeTransitionSpec());
            lastShotLabel = Utf8String("(door)");
        });
    });
}

bool FpsCampaignSession::IsObjectivePersistedComplete(const char* objectiveId) const noexcept {
    if (objectiveId == nullptr || objectiveId[0] == '\0') {
        return false;
    }
    for (std::size_t i = 0; i < completedObjectiveIds.GetSize(); ++i) {
        if (std::strcmp(completedObjectiveIds[i].CStr(), objectiveId) == 0) {
            return true;
        }
    }
    return false;
}

void FpsCampaignSession::CompleteObjectiveId(const char* objectiveId) noexcept {
    if (objectiveId == nullptr || objectiveId[0] == '\0') {
        return;
    }
    if (sceneManager != nullptr) {
        const SceneInstanceId mapInstance = ActiveMapInstance();
        sceneManager->GetWorld().Entities().ForEach([&](GameObject* object) {
            if (object == nullptr || object->GetSceneInstanceId() != mapInstance) {
                return;
            }
            ObjectiveMarkerComponent* marker = object->GetComponent<ObjectiveMarkerComponent>();
            if (marker == nullptr || std::strcmp(marker->GetObjectiveId().CStr(), objectiveId) != 0) {
                return;
            }
            marker->SetCompleted(true);
            marker->SetCompletedCount(marker->GetRequiredCount());
        });
    }
    if (!IsObjectivePersistedComplete(objectiveId)) {
        completedObjectiveIds.PushBack(Utf8String(objectiveId));
    }
    lastShotLabel = Utf8String(std::format("(objective: {})", objectiveId).c_str());
}

void FpsCampaignSession::ApplyPersistedObjectives(GameWorld& world, const SceneInstanceId instanceId) noexcept {
    if (instanceId == kInvalidSceneInstanceId || completedObjectiveIds.GetSize() == 0) {
        return;
    }
    world.Entities().ForEach([&](GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != instanceId) {
            return;
        }
        ObjectiveMarkerComponent* marker = object->GetComponent<ObjectiveMarkerComponent>();
        if (marker == nullptr) {
            return;
        }
        if (IsObjectivePersistedComplete(marker->GetObjectiveId().CStr())) {
            marker->SetCompleted(true);
            marker->SetCompletedCount(marker->GetRequiredCount());
        }
    });
}

void FpsCampaignSession::MaybeCompleteObjectivesForDestination(const Utf8String& destinationScenePath) noexcept {
    if (Utf8Contains(destinationScenePath, "fps_indoor_bunker")) {
        CompleteObjectiveId(kReachBunkerObjectiveId);
    }
}

void FpsCampaignSession::RequestLevelTransition(const LevelTransitionSpec& spec) noexcept {
    MaybeCompleteObjectivesForDestination(spec.scenePath);
    presentation = spec;
    levelDirector.Request(presentation);
}

void FpsCampaignSession::FinalizeMapInstance(const SceneInstanceId instanceId) noexcept {
    if (sceneManager == nullptr || instanceId == kInvalidSceneInstanceId) {
        return;
    }
    if (instanceId == physicsFinalizedInstance) {
        return;
    }
    GameWorld& world = sceneManager->GetWorld();
    mapRuntime.FinalizeLoadedMap(world, physics, instanceId, sceneManager.Get());
    BindRequireInteractPortals(world, instanceId);
    ApplyPersistedObjectives(world, instanceId);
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
    baseControlHints = Utf8String(
            "WASD · V fly/char · LMB fire · R reload · Q swap · E use · F5 save · portals · F1 capture");
    helpHud.SetControlHints(baseControlHints.CStr());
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
    GameObject* playerObject = player.TryResolve(world);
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
            if (portalComponent->GetRequireInteract() || !portalComponent->IsEnabled()) {
                return;
            }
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
        RequestLevelTransition(portal.MakeTransitionSpec());
    });
}

void FpsCampaignSession::TryCheckpointSave(IInput& input, GameWorld& world) noexcept {
    (void)world;
    if (!input.IsKeyPressedThisFrame(GLFW_KEY_F5)) {
        return;
    }
    if (player.TryResolve(world) != nullptr && player.TryResolve(world)->GetComponent<TransformComponent>() != nullptr) {
        const TransformComponent* tr = player.TryResolve(world)->GetComponent<TransformComponent>();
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
    GameObject* playerObject = player.TryResolve(world);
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
    if (checkpoint.TrySaveToDisk()) {
        lastShotLabel = Utf8String("(saved)");
    } else {
        lastShotLabel = Utf8String("(save failed)");
    }
}

void FpsCampaignSession::AppendActiveObjectiveLine(Utf8String& out) const noexcept {
    if (sceneManager == nullptr) {
        return;
    }
    const SceneInstanceId mapInstance = ActiveMapInstance();
    if (mapInstance == kInvalidSceneInstanceId) {
        return;
    }
    sceneManager->GetWorld().Entities().ForEach([&](GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != mapInstance) {
            return;
        }
        const ObjectiveMarkerComponent* marker = object->GetComponent<ObjectiveMarkerComponent>();
        if (marker == nullptr || marker->IsCompleted()) {
            return;
        }
        const char* label =
                !marker->GetDisplayName().IsEmpty() ? marker->GetDisplayName().CStr() : marker->GetObjectiveId().CStr();
        if (label == nullptr || label[0] == '\0') {
            return;
        }
        if (!out.IsEmpty()) {
            out.AppendUtf8(" · ");
        } else {
            out.AppendUtf8("obj ");
        }
        out.AppendUtf8(label);
        if (marker->GetRequiredCount() > 1) {
            out.AppendUtf8(std::format(" ({}/{})", marker->GetCompletedCount(), marker->GetRequiredCount()).c_str());
        }
    });
}

Utf8String FpsCampaignSession::FindNearbyInteractPrompt(GameWorld& world) const noexcept {
    const GameObject* playerObject = player.TryResolve(world);
    if (playerObject == nullptr) {
        return {};
    }
    const SceneInstanceId mapInstance = ActiveMapInstance();
    Utf8String bestPrompt{};
    float bestDist2 = 1.0e30F;
    const Vector3 playerPos = playerObject->GetWorldMatrix().TranslationVector();

    world.Entities().ForEachActive([&](GameObject* object) {
        if (object == nullptr || object == playerObject) {
            return;
        }
        if (mapInstance != kInvalidSceneInstanceId && object->GetSceneInstanceId() != mapInstance) {
            return;
        }
        InteractableComponent* interactable = object->GetComponent<InteractableComponent>();
        if (interactable == nullptr || !interactable->IsEnabled() || !interactable->CanInteract(*playerObject)) {
            return;
        }
        const Usable3DComponent* usable = object->GetComponent<Usable3DComponent>();
        if (usable != nullptr && usable->IsEnabled()) {
            if (!ArrayContainsVisitor(usable->GetOverlappingVisitors(), playerObject)) {
                return;
            }
        }
        const Vector3 ownerPos = object->GetWorldMatrix().TranslationVector();
        const Vector3 delta = ownerPos - playerPos;
        const float dist2 = delta.LengthSquared();
        if (dist2 >= bestDist2) {
            return;
        }
        bestDist2 = dist2;
        bestPrompt = Utf8String(interactable->GetPromptText());
    });
    return bestPrompt;
}

void FpsCampaignSession::UpdateHelpDetail() noexcept {
    const char* mode =
            player.GetLocomotion().GetMode() == FpsPlayerLocomotion::Mode::Fly ? "fly" : "character";
    const SceneLoadProgress progress = levelDirector.GetLoadProgress();
    const char* mapWarning = mapLoadFailed ? " | MAP LOAD FAILED" : "";
    Utf8String objectiveLine{};
    AppendActiveObjectiveLine(objectiveLine);
    const char* objectivePart = objectiveLine.IsEmpty() ? "" : objectiveLine.CStr();
    const char* objectiveSep = objectiveLine.IsEmpty() ? "" : " | ";

    Utf8String interactPrompt{};
    if (sceneManager != nullptr) {
        interactPrompt = FindNearbyInteractPrompt(sceneManager->GetWorld());
    }
    if (!interactPrompt.IsEmpty()) {
        Utf8String hints = Utf8String("[E] ");
        hints.AppendUtf8(interactPrompt);
        hints.AppendUtf8(" · ");
        hints.AppendUtf8(baseControlHints);
        helpHud.SetControlHints(hints.CStr());
    } else {
        helpHud.SetControlHints(baseControlHints.CStr());
    }

    helpDetailLine = Utf8String(
            std::format(
                    "{} | {} | ammo {}/{} | encounter {}{}{} | load {:.0f}% | {} {}",
                    mode,
                    presentation.scenePath.CStr(),
                    player.GetWeapon() != nullptr ? player.GetWeapon()->GetAmmoInMag() : 0,
                    player.GetWeapon() != nullptr ? player.GetWeapon()->GetAmmoReserve() : 0,
                    encounters.GetStatusLine().CStr(),
                    objectiveSep,
                    objectivePart,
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
    (void)scene;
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
        GameObject* playerObject = player.TryResolve(world);
        if (input.IsKeyPressedThisFrame(GLFW_KEY_Q) && playerObject != nullptr) {
            if (HitscanWeapon3DComponent* weapon = player.GetWeapon()) {
                if (WeaponLoadout3DComponent* loadout = playerObject->GetComponent<WeaponLoadout3DComponent>()) {
                    loadout->TryCycleNext(*weapon);
                }
            }
        }
        if (input.IsKeyPressedThisFrame(GLFW_KEY_E) && playerObject != nullptr) {
            (void)world.Gameplay().InteractPress(*playerObject);
        }
        GameObject* fireInstigator = playerObject;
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
    encounters.Tick(world, encounterMap, player.TryResolve(world));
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

}  // namespace Afire