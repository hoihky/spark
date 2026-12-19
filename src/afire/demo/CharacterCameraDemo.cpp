#include "afire/demo/CharacterCameraDemo.hpp"

#include "afire/animation/character/CharacterIntent.hpp"
#include "afire/animation/character/CharacterSimulationPipeline.hpp"
#include "afire/ecs/components/animation/AnimationLayerStackComponent.hpp"
#include "afire/ecs/components/character/Character3DVisualComponent.hpp"
#include "afire/ecs/components/physics/3d/PhysicsLayer3DComponent.hpp"
#include "afire/ecs/components/gameplay/CombatHurtFlash3DComponent.hpp"
#include "afire/ecs/components/gameplay/GameplayTeamComponent.hpp"
#include "afire/ecs/components/physics/3d/Hurtbox3DComponent.hpp"
#include "afire/physics/3d/CollisionFilter3D.hpp"
#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/demo/DemoFoundation.hpp"

#include "afire/audio/SoundFileLoader.hpp"
#include "afire/audio/SoundEngine.hpp"

#include "afire/ecs/components/animation/AnimationEventReceiverComponent.hpp"
#include "afire/ecs/components/animation/AnimationMeleeHitComponent.hpp"
#include "afire/ecs/components/animation/RootMotionComponent.hpp"
#include "afire/ecs/components/animation/AttachmentSocketComponent.hpp"
#include "afire/ecs/components/animation/SkeletonDebugDrawComponent.hpp"
#include "afire/ecs/components/animation/Character3DAnimFsmComponent.hpp"
#include "afire/ecs/components/gameplay/DamageableComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/camera/SpringArm3DComponent.hpp"
#include "afire/ecs/components/physics/3d/CapsuleCollider3DComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/scene/submit/SkinnedAnimationService.hpp"
#include "afire/scene/submit/SkinnedSceneDrawMaterialApplicator.hpp"
#include "afire/ecs/components/world/SceneSpatialPolicyComponent.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"
#include "afire/scene/material/GltfMaterial.hpp"
#include "afire/physics/3d/CharacterController3D.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <print>

namespace Afire {

namespace {

/** Character camera demo ground: scale the built-in 64×64 m GroundPlane slot by this factor. */
constexpr float kCharGroundLayoutScale = 3.0F;
constexpr float kCharGroundHalfExtent = Afire::kSceneGroundHalfExtent * kCharGroundLayoutScale;
constexpr float kCharTreeGroundInset = 8.0F;
constexpr float kCharTreeMaxRadius = kCharGroundHalfExtent - kCharTreeGroundInset;
/** Ground plane mesh vertices sit at Y=0 (see Mesh::CreateGroundPlane). */
constexpr float kCharGroundPlaneY = 0.0F;
/**
 * Billboard tree glTF roots sit at the trunk base (local Y=0). Do not use mesh AABB min Y — crossed
 * card geometry extends below the visible trunk and causes floating if aligned to boundsMin.
 */
constexpr float kTreeGroundAnchorLocalY = 0.0F;

struct CharTreePlacement {
    float x = 0.0F;
    float z = 0.0F;
    float yawRadians = 0.0F;
    float targetHeightM = 4.0F;
    bool useLargeTree = true;
};

/** Normalized XZ offset in [-1, 1] before scaling to @ref kCharTreeMaxRadius. */
struct CharTreeLayoutSpec {
    float normX = 0.0F;
    float normZ = 0.0F;
    float yawRadians = 0.0F;
    float targetHeightM = 4.0F;
    bool useLargeTree = true;
};

[[nodiscard]] CharTreePlacement MakeTreePlacement(const CharTreeLayoutSpec& spec) noexcept {
    CharTreePlacement out{};
    float x = spec.normX * kCharTreeMaxRadius;
    float z = spec.normZ * kCharTreeMaxRadius;
    const float radiusSq = x * x + z * z;
    const float maxRadiusSq = kCharTreeMaxRadius * kCharTreeMaxRadius;
    if (radiusSq > maxRadiusSq && radiusSq > 1.0e-8F) {
        const float shrink = kCharTreeMaxRadius / std::sqrt(radiusSq);
        x *= shrink;
        z *= shrink;
    }
    out.x = x;
    out.z = z;
    out.yawRadians = spec.yawRadians;
    out.targetHeightM = spec.targetHeightM;
    out.useLargeTree = spec.useLargeTree;
    return out;
}

[[nodiscard]] Afire::GameObject* SpawnCharacterCameraTree(
        Afire::GameWorld& w,
        Afire::Array<Afire::GameObject*>& roots,
        const Afire::GltfAsset& asset,
        const CharTreePlacement& placement,
        const char* name) {
    if (!asset.mesh) {
        return nullptr;
    }

    Afire::Vector3 boundsMin{};
    Afire::Vector3 boundsMax{};
    float uniformScale = 1.0F;
    if (asset.mesh->TryComputeAxisAlignedBounds(boundsMin, boundsMax)) {
        const float height = std::max(1.0e-4F, boundsMax.y - boundsMin.y);
        uniformScale = placement.targetHeightM / height;
    }

    Afire::GameObject* tree = w.Entities().Create();
    tree->GetName() = Afire::Utf8String(name);
    Afire::TransformComponent* tr = tree->AddComponent<Afire::TransformComponent>();
    tr->SetUniformScale(uniformScale);
    tr->SetTranslation({
            placement.x,
            kCharGroundPlaneY - kTreeGroundAnchorLocalY * uniformScale,
            placement.z});
    tr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, placement.yawRadians));
    const Afire::Vector3 meshAlbedo =
            (asset.PrimaryMaterial().HasAnyTexture() || asset.PrimaryBaseColor())
                    ? Afire::Vector3::One
                    : Afire::Vector3{0.42F, 0.68F, 0.34F};
    tree->AddComponent<Afire::MeshComponent>(asset.mesh, Afire::SceneMeshSlot::Custom, meshAlbedo);
    if (asset.PrimaryMaterial().HasAnyTexture() || asset.PrimaryBaseColor()) {
        if (Afire::MaterialComponent* mat = tree->AddComponent<Afire::MaterialComponent>()) {
            Afire::ApplyGltfMaterialDesc(*mat, asset.PrimaryMaterial());
        }
    } else if (Afire::MaterialComponent* mat = tree->AddComponent<Afire::MaterialComponent>()) {
        mat->SetTint(meshAlbedo);
        mat->SetMetallic(0.0F);
        mat->SetRoughness(0.72F);
    }

    if (placement.useLargeTree) {
        tree->AddComponent<Afire::CapsuleCollider3DComponent>(
                0.55F,
                6.0F,
                Afire::CapsuleDirection3D::Y,
                Afire::Vector3{0.0F, 3.0F, 0.0F});
    } else {
        tree->AddComponent<Afire::CapsuleCollider3DComponent>(
                0.4F,
                2.6F,
                Afire::CapsuleDirection3D::Y,
                Afire::Vector3{0.0F, 1.3F, 0.0F});
    }

    roots.PushBack(tree);
    return tree;
}

}  // namespace

void CharacterCameraDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context)
{
        roots.Clear();
        characterRoot = nullptr;
        characterRootTr = nullptr;
        characterVisual = nullptr;
        characterVisualTr = nullptr;
        characterController = nullptr;
        characterBody = nullptr;
        playerAnimator = nullptr;
        useSkinnedAvatar = false;
        skyTransform = nullptr;
        charSkyMesh = nullptr;
        charSkyComp = nullptr;
        charSkyMat = nullptr;
        charSkyHasEquirect = false;
        groundDiffTex.Reset();
        skyBoxMesh.Reset();
        skyEquirectTex.Reset();

        rig = {};
        rig.mode = Afire::CharacterCameraMode::ThirdPerson;
        rig.characterPosition = {0.0F, rig.groundY, 2.5F};
        rig.characterVisualYaw = 0.0F;
        rig.cameraYaw = 0.0F;
        rig.cameraPitch = -0.12F;
        rig.thirdPersonPivotHeight = 1.55F;
        rig.thirdPersonFocusAhead = 0.35F;
        rig.thirdPersonCameraLift = 0.5F;
        rig.characterFacingYawOffset = 0.0F;
        rig.characterRootBindOrientation = Afire::Quaternion::Identity;
        rig.characterLocalForward = Afire::Vector3{0.0F, 0.0F, -1.0F};

        const char* kGround = "afire/char/ground";
        const char* kCube = "afire/char/unit_cube";

        groundDiffTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("CharGroundDiffuse"));
        const bool loadedSoil = DemoAssets::TryLoadCharacterCameraSoilTexture(*groundDiffTex);
        if (!loadedSoil) {
            *groundDiffTex = Afire::Texture2D::CreateSoilPattern(256, 256);
            w.Assets().RegisterTexture(groundDiffTex, "afire/char/soil_fallback");
        } else {
            w.Assets().RegisterTexture(groundDiffTex, "afire/char/ground_soil");
        }

        const float groundUvRepeat = DemoAssets::ProceduralTextureSpanWorldUnits(kCharGroundHalfExtent);
        groundAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("CharGroundMesh"));
        *groundAsset = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent, groundUvRepeat);
        w.Assets().RegisterMesh(groundAsset, kGround);

        unitCubeAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("CharCube"));
        *unitCubeAsset = Afire::Mesh::CreateUnitCube();
        w.Assets().RegisterMesh(unitCubeAsset, kCube);

        skyBoxMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("CharSkySphere"));
        *skyBoxMesh = Afire::Mesh::CreateSkySphere(1.0F, 16, 32);
        skyEquirectTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("CharSkyEquirect"));
        Afire::Texture2D skyDecoded;
        if (Afire::Texture2D::TryLoadFromFile(AFIRE_SKY_TEXTURE_PATH, skyDecoded)) {
            *skyEquirectTex = Afire::MoveTemp(skyDecoded);
            charSkyHasEquirect = true;
            w.Assets().RegisterTexture(skyEquirectTex, "afire/char/sky_equirect");
        } else {
            Afire::Utf8String altSky(AFIRE_ASSETS_DIR);
            altSky.AppendUtf8("/textures/sky/equirect_sky_1k.hdr");
            if (Afire::Texture2D::TryLoadFromFile(altSky.CStr(), skyDecoded)) {
                *skyEquirectTex = Afire::MoveTemp(skyDecoded);
                charSkyHasEquirect = true;
                w.Assets().RegisterTexture(skyEquirectTex, "afire/char/sky_equirect");
            }
        }

        Afire::GameObject* skyObj = w.Entities().Create();
        skyObj->GetName() = Afire::Utf8String("CharSky");
        skyTransform = skyObj->AddComponent<Afire::TransformComponent>();
        charSkyMesh = skyObj->AddComponent<Afire::MeshComponent>(skyBoxMesh, Afire::Vector3::One);
        charSkyComp = skyObj->AddComponent<Afire::SkyComponent>(Afire::SceneSkyMode::Box);
        charSkyMat = skyObj->AddComponent<Afire::MaterialComponent>();
        roots.PushBack(skyObj);
        ApplyCharacterSkyVisuals();

        Afire::GameObject* ground = w.Entities().Create();
        ground->GetName() = Afire::Utf8String("CharGround");
        Afire::TransformComponent* groundTr = ground->AddComponent<Afire::TransformComponent>();
        groundTr->SetUniformScale(kCharGroundLayoutScale);
        // Custom mesh carries authored UV span; GroundPlane slot would ignore it and only draw the built-in plane.
        ground->AddComponent<Afire::MeshComponent>(groundAsset, Afire::Vector3::One);
        if (Afire::MaterialComponent* gm = ground->AddComponent<Afire::MaterialComponent>(
                    groundDiffTex, Afire::Vector3::One)) {
            gm->SetMetallic(0.0F);
            gm->SetRoughness(0.82F);
        }
        ground->AddComponent<Afire::SceneSpatialPolicyComponent>(
                Afire::ScenePartitionKind::BoundingVolumeHierarchy);
        if (auto* envLayer = ground->AddComponent<Afire::PhysicsLayer3DComponent>()) {
            envLayer->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));
            envLayer->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());
        }
        roots.PushBack(ground);

        SpawnForestTrees(w);
        characterPhysics.GetQueries3D().RebuildStatics(w);

        characterRoot = w.Entities().Create();
        characterRoot->GetName() = Afire::Utf8String("Player");
        characterRootTr = characterRoot->AddComponent<Afire::TransformComponent>();
        characterRootTr->SetTranslation(rig.characterPosition);
        characterRootTr->SetRotation(
                Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, rig.characterVisualYaw));
        characterController = characterRoot->AddComponent<Afire::CharacterController3DComponent>(
                0.36F, Afire::Vector3{0.0F, 0.88F, 0.0F});
        characterController->SetGravityScale(0.0F);
        characterController->SetStepOffset(0.2F);
        characterController->SetCategoryBits(
                Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player));
        characterController->SetMaskBits(
                Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment)
                | Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));
        characterBody = characterRoot->AddComponent<Afire::Character3DBodyComponent>();
        characterBody->SetArbitrationMode(Afire::MotionArbitrationMode::GameplayDriven);
        if (auto* playerTeam = characterRoot->AddComponent<Afire::GameplayTeamComponent>()) {
            playerTeam->SetTeamId(1);
        }
        roots.PushBack(characterRoot);

        characterVisualFootOffsetY = 0.0F;
        humanModelYawOffset = 0.0F;
        humanModelBindFix = Afire::Quaternion::Identity;
        characterAvatarHudName = Afire::Utf8String{};
        characterSkinnedMesh = nullptr;
        attackSocketMarker = nullptr;
        attackSocket = nullptr;
        footIk = nullptr;
        aimIk = nullptr;
        skeletonDebugDraw = nullptr;
        meleeTargets.Clear();
        foxAssetReady = false;
        cesiumAssetReady = false;

        Afire::Utf8String cesiumPath(AFIRE_ASSETS_DIR);
        cesiumPath.AppendUtf8("/models/CesiumMan.glb");
        Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
        foxPath.AppendUtf8("/models/Fox.glb");
        {
            const Afire::AssetLoadOutcome<Afire::SkinnedGltfAsset> cesiumLoad =
                    w.Assets().TryLoadSkinnedGltf(cesiumPath.CStr());
            cesiumAssetCached = cesiumLoad.value;
            if (!cesiumLoad.ok) {
                const Afire::Utf8String err = cesiumLoad.errorMessage.IsEmpty()
                        ? w.Assets().GetLoadError(cesiumPath.CStr(), Afire::AssetLoadJobKind::SkinnedGltf)
                        : cesiumLoad.errorMessage;
                std::fprintf(stderr, "Afire: CharacterCamera CesiumMan load failed: %s\n", err.CStr());
            }
        }
        {
            const Afire::AssetLoadOutcome<Afire::SkinnedGltfAsset> foxLoad =
                    w.Assets().TryLoadSkinnedGltf(foxPath.CStr());
            foxAssetCached = foxLoad.value;
            if (!foxLoad.ok) {
                const Afire::Utf8String err = foxLoad.errorMessage.IsEmpty()
                        ? w.Assets().GetLoadError(foxPath.CStr(), Afire::AssetLoadJobKind::SkinnedGltf)
                        : foxLoad.errorMessage;
                std::fprintf(stderr, "Afire: CharacterCamera Fox load failed: %s\n", err.CStr());
            }
        }
        cesiumAssetReady = cesiumAssetCached.mesh && cesiumAssetCached.skeleton;
        foxAssetReady = foxAssetCached.mesh && foxAssetCached.skeleton;
        if (cesiumAssetCached.PrimaryBaseColor()) {
            w.Assets().RegisterTexture(cesiumAssetCached.PrimaryBaseColor(), "afire/char/cesium_basecolor");
        }
        if (foxAssetCached.PrimaryBaseColor()) {
            w.Assets().RegisterTexture(foxAssetCached.PrimaryBaseColor(), "afire/char/fox_basecolor");
        }

        if (foxAssetReady || cesiumAssetReady) {
            const CharAvatarModel initialModel = foxAssetReady ? CharAvatarModel::Fox : CharAvatarModel::CesiumMan;
            ApplyAvatarModel(initialModel);
            SpawnMeleeTrainingDummies(w);
        } else {
            useSkinnedAvatar = false;
            rig.characterFacingYawOffset = 0.0F;
            rig.characterRootBindOrientation = Afire::Quaternion::Identity;
            characterAvatarHudName = Afire::Utf8String("Primitives (CesiumMan.glb / Fox.glb missing)");
            playerAnimator = nullptr;
            charAnimFsm = nullptr;
            auto setupPart = [&](const char* name, Afire::Vector3 localPos, Afire::Vector3 localScale, Afire::Vector3 albedo) {
                Afire::GameObject* part = w.Entities().Create();
                part->GetName() = Afire::Utf8String(name);
                part->SetParent(characterRoot);
                Afire::TransformComponent* tr = part->AddComponent<Afire::TransformComponent>();
                tr->SetTranslation(localPos);
                tr->SetScale(localScale);
                part->AddComponent<Afire::MeshComponent>(
                        unitCubeAsset, Afire::SceneMeshSlot::UnitCube, albedo);
                if (Afire::MaterialComponent* m = part->AddComponent<Afire::MaterialComponent>()) {
                    m->SetTint(albedo);
                    m->SetMetallic(0.06F);
                    m->SetRoughness(0.52F);
                }
                roots.PushBack(part);
            };
            setupPart("CharBody", {0.0F, 0.42F, 0.0F}, {0.34F, 0.82F, 0.24F}, {0.32F, 0.52F, 0.9F});
            setupPart("CharHead", {0.0F, 0.98F, 0.0F}, {0.22F, 0.22F, 0.22F}, {0.92F, 0.72F, 0.58F});
        }

        AddPointLight(w, {12.0F, 14.0F, 10.0F}, {0.95F, 0.9F, 0.75F}, 3.2F, 45.0F);
        AddPointLight(w, {-14.0F, 9.0F, -8.0F}, {0.45F, 0.65F, 1.0F}, 2.4F, 38.0F);

        helpHud.Mount(w, "Character camera");
        helpHud.SetControlHints(
                "WASD walk · Shift sprint · F melee · H hurt · R root motion · B skeleton · M model · V FP · F1");

        Afire::GameObject* springArmRig = w.Entities().Create();
        springArmRig->GetName() = Afire::Utf8String("CharSpringArmRig");
        springArmRig->SetParent(characterRoot);
        Afire::TransformComponent* armTr = springArmRig->AddComponent<Afire::TransformComponent>();
        armTr->SetTranslation({0.0F, 0.0F, 0.0F});
        Afire::SpringArm3DComponent* springArm = springArmRig->AddComponent<Afire::SpringArm3DComponent>();
        springArm->SetPivotTarget(characterRoot);
        springArm->SetSocketOffset({0.0F, 1.55F, 0.0F});
        springArm->SetArmLength(4.2F);
        springArm->SetPitchRadians(-0.22F);
        roots.PushBack(springArmRig);

        if (audioEngine != nullptr) {
            audioEngine->ClearBackgroundMusic();
            audioEngine = nullptr;
        }
        audioEngine = context.TryGetSoundEngine();
        if (audioEngine != nullptr && audioEngine->IsRunning()) {
            if (Afire::SharedPtr<Afire::SoundClip> bgm =
                        Afire::TryLoadSoundClipFromBundledAsset("assets/audio/time_for_adventure.mp3")) {
                audioEngine->SetBackgroundMusic(bgm, 0.28F, true);
            }
        }

        context.GetInput().SetCursorCaptured(true);
    }

void CharacterCameraDemo::Unload(Afire::GameWorld& w)
{
        helpHud.Unmount(w);
        if (audioEngine != nullptr) {
            audioEngine->ClearBackgroundMusic();
            audioEngine = nullptr;
        }
        for (std::size_t i = 0; i < roots.GetSize(); ++i) {
            if (roots[i] != nullptr) {
                w.DestroyGameObject(roots[i]);
            }
        }
        roots.Clear();
        characterRoot = nullptr;
        characterRootTr = nullptr;
        characterVisual = nullptr;
        characterVisualTr = nullptr;
        characterController = nullptr;
        characterBody = nullptr;
        playerAnimator = nullptr;
        charAnimFsm = nullptr;
        animEventReceiver = nullptr;
        meleeHit = nullptr;
        rootMotion = nullptr;
        attackSocketMarker = nullptr;
        attackSocket = nullptr;
        footIk = nullptr;
        aimIk = nullptr;
        skeletonDebugDraw = nullptr;
        meleeTargets.Clear();
        characterSkinnedMesh = nullptr;
        foxAssetReady = false;
        cesiumAssetReady = false;
        foxAssetCached = {};
        cesiumAssetCached = {};
        useSkinnedAvatar = false;
        characterVisualFootOffsetY = 0.0F;
        humanModelYawOffset = 0.0F;
        humanModelBindFix = Afire::Quaternion::Identity;
        characterAvatarHudName = Afire::Utf8String{};
        skyTransform = nullptr;
        charSkyMesh = nullptr;
        charSkyComp = nullptr;
        charSkyMat = nullptr;
        groundAsset.Reset();
        unitCubeAsset.Reset();
        groundDiffTex.Reset();
        skyBoxMesh.Reset();
        skyEquirectTex.Reset();
    }

void CharacterCameraDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context)
{
        Afire::IInput& in = context.GetInput();
        if (in.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
            in.SetCursorCaptured(!in.IsCursorCaptured());
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_V)) {
            rig.ToggleCameraMode();
        }
        if (useSkinnedAvatar && in.IsKeyPressedThisFrame(GLFW_KEY_M)) {
            const CharAvatarModel next = activeAvatarModel == CharAvatarModel::Fox ? CharAvatarModel::CesiumMan
                                                                                   : CharAvatarModel::Fox;
            if (IsAvatarAssetReady(next)) {
                ApplyAvatarModel(next);
            }
        }
        if (in.IsCursorCaptured()) {
            rig.AddLook(in.GetMouseDeltaX(), in.GetMouseDeltaY());
        }
        const Afire::Vector3 posBeforeWalk = rig.characterPosition;
        rig.ProcessWalk(in, timing.deltaTimeSeconds);
        Afire::Vector3 wishVel = Afire::Vector3::Zero;
        if (timing.deltaTimeSeconds > 1.0e-6F) {
            wishVel = (rig.characterPosition - posBeforeWalk) * (1.0F / timing.deltaTimeSeconds);
            wishVel.y = 0.0F;
        }
        rig.characterPosition = posBeforeWalk;

        const bool moving = in.IsKeyDown(GLFW_KEY_W) || in.IsKeyDown(GLFW_KEY_S) || in.IsKeyDown(GLFW_KEY_A)
                || in.IsKeyDown(GLFW_KEY_D);
        const bool sprint = moving
                && (in.IsKeyDown(GLFW_KEY_LEFT_SHIFT) || in.IsKeyDown(GLFW_KEY_RIGHT_SHIFT));

        if (characterBody != nullptr && characterController != nullptr && characterRoot != nullptr
                && characterRootTr != nullptr) {
            characterRootTr->SetTranslation(rig.characterPosition);
            Afire::CharacterIntent intent{};
            intent.wishVelocityWorld = wishVel;
            intent.sprint = sprint;
            Afire::CharacterSimulationPipelineConfig pipelineConfig{};
            pipelineConfig.controllerSettings.gravityY = 0.0F;
            pipelineConfig.controllerSettings.maxFallSpeed = 0.0F;
            pipelineConfig.controllerSettings.broadPhaseCellSize = 4.0F;
            Afire::CharacterSimulationPreAnimationParams preAnim{
                    characterRoot->GetWorld(),
                    timing,
                    *characterBody,
                    intent,
                    pipelineConfig,
                    &characterPhysics.GetQueries3D(),
            };
            Afire::RunPreAnimationControllerFirst(preAnim);
            const Afire::Vector3 resolved = characterRootTr->GetLocalTransform().translation;
            rig.characterPosition.x = resolved.x;
            rig.characterPosition.y = rig.groundY;
            rig.characterPosition.z = resolved.z;
            characterRootTr->SetTranslation(rig.characterPosition);
        } else if (timing.deltaTimeSeconds > 1.0e-6F) {
            rig.characterPosition.x = posBeforeWalk.x + wishVel.x * timing.deltaTimeSeconds;
            rig.characterPosition.z = posBeforeWalk.z + wishVel.z * timing.deltaTimeSeconds;
            rig.characterPosition.y = rig.groundY;
        }

        if (useSkinnedAvatar && aimIk != nullptr && aimIk->IsEnabled()) {
            aimIk->SetUseMainCamera(false);
            aimIk->SetWorldTarget(rig.CameraWorldPosition());
        }
        if (useSkinnedAvatar && charAnimFsm != nullptr) {
            if (moving) {
                charAnimFsm->ClearManualClip();
            }
            float moveX = 0.0F;
            float moveZ = 0.0F;
            if (in.IsKeyDown(GLFW_KEY_W)) {
                moveZ += 1.0F;
            }
            if (in.IsKeyDown(GLFW_KEY_S)) {
                moveZ -= 1.0F;
            }
            if (in.IsKeyDown(GLFW_KEY_D)) {
                moveX += 1.0F;
            }
            if (in.IsKeyDown(GLFW_KEY_A)) {
                moveX -= 1.0F;
            }
            const float mag = std::sqrt(moveX * moveX + moveZ * moveZ);
            float speedParam = 0.0F;
            if (mag > 1.0e-3F) {
                const float normalized = std::min(mag, 1.0F);
                const float walk = charAnimFsm->GetWalkSpeedThreshold();
                const float run = charAnimFsm->GetRunSpeedThreshold();
                if (sprint) {
                    speedParam = run;
                } else {
                    // Keyboard axes are digital (mag=1 for W alone); keep walk unless sprinting.
                    speedParam = walk * normalized;
                }
            }
            charAnimFsm->SetLocomotionBlendEnabled(true);
            charAnimFsm->SetLocomotionAnalogSpeed(speedParam);
            const float wishYaw = rig.mode == Afire::CharacterCameraMode::ThirdPerson
                    ? (rig.characterVisualYaw + rig.characterFacingYawOffset)
                    : rig.cameraYaw;
            charAnimFsm->SetWishFacingYawRadians(wishYaw);
        }
        if (useSkinnedAvatar && playerAnimator != nullptr && charAnimFsm != nullptr) {
            const std::uint32_t clipCount = playerAnimator->GetClipCount();
            auto playManualClip = [&](const std::uint32_t clip, const Afire::AnimLoopMode loop) {
                if (clip >= clipCount) {
                    return;
                }
                charAnimFsm->SetManualClip(clip, loop);
                playerAnimator->SetLoopMode(loop);
                playerAnimator->SetClipIndexWithCrossfade(clip, 0.2F);
            };
            if (in.IsKeyPressedThisFrame(GLFW_KEY_1)) {
                playManualClip(0, Afire::AnimLoopMode::Loop);
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_2) && clipCount > 1) {
                playManualClip(1, Afire::AnimLoopMode::Loop);
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_3) && clipCount > 2) {
                playManualClip(2, Afire::AnimLoopMode::Loop);
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_4)) {
                const std::uint32_t cur = playerAnimator->GetClipIndex();
                charAnimFsm->SetManualClip(cur, Afire::AnimLoopMode::Once);
                playerAnimator->SetLoopMode(Afire::AnimLoopMode::Once);
                playerAnimator->RestartCurrentClip();
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_LEFT_BRACKET) && clipCount > 0) {
                const std::uint32_t cur = playerAnimator->GetClipIndex();
                const std::uint32_t next = (cur + clipCount - 1) % clipCount;
                playManualClip(next, Afire::AnimLoopMode::Loop);
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_RIGHT_BRACKET) && clipCount > 0) {
                const std::uint32_t cur = playerAnimator->GetClipIndex();
                const std::uint32_t next = (cur + 1) % clipCount;
                playManualClip(next, Afire::AnimLoopMode::Loop);
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_F)) {
                charAnimFsm->RequestAttack();
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_H)) {
                charAnimFsm->RequestHurt();
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_B) && skeletonDebugDraw != nullptr) {
                skeletonDebugDraw->ToggleEnabled();
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_K) && footIk != nullptr) {
                footIk->SetEnabled(!footIk->IsEnabled());
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_L) && aimIk != nullptr) {
                aimIk->SetEnabled(!aimIk->IsEnabled());
            }
        }
        if (characterRootTr != nullptr) {
            characterRootTr->SetTranslation(rig.characterPosition);
            characterRootTr->SetUniformScale(1.0F);
            const Afire::Quaternion qYaw = Afire::Quaternion::FromAxisAngle(
                    Afire::Vector3::UnitY, rig.characterVisualYaw + humanModelYawOffset);
            characterRootTr->SetRotation(
                    useSkinnedAvatar ? (qYaw * humanModelBindFix).Normalized() : qYaw);
        }
        {
            const char* modeLabel =
                    rig.mode == Afire::CharacterCameraMode::FirstPerson ? "1st person" : "3rd person";
            Afire::Utf8String animHud;
            if (useSkinnedAvatar && playerAnimator != nullptr) {
                const Afire::Utf8String& clipName = playerAnimator->GetClipName(playerAnimator->GetClipIndex());
                const char* loopLabel = "loop";
                switch (playerAnimator->GetLoopMode()) {
                    case Afire::AnimLoopMode::Once:
                        loopLabel = "once";
                        break;
                    case Afire::AnimLoopMode::Hold:
                        loopLabel = "hold";
                        break;
                    default:
                        break;
                }
                const char* driveLabel = "auto";
                if (charAnimFsm != nullptr) {
                    if (charAnimFsm->IsDead()) {
                        driveLabel = "dead";
                    } else if (charAnimFsm->IsManualClipActive()) {
                        driveLabel = "manual";
                    } else if (moving) {
                        driveLabel = sprint ? "run" : "walk";
                    } else {
                        driveLabel = "idle";
                    }
                }
                Afire::Utf8String blendHud;
                if (playerAnimator->IsLocomotionBlending()) {
                    const Afire::Utf8String& clipAName =
                            playerAnimator->GetClipName(playerAnimator->GetLocomotionBlendClipA());
                    const Afire::Utf8String& clipBName =
                            playerAnimator->GetClipName(playerAnimator->GetLocomotionBlendClipB());
                    blendHud = Afire::Utf8String(
                            std::format(
                                    " blend {}↔{} {:.0f}%",
                                    clipAName.CStr(),
                                    clipBName.CStr(),
                                    playerAnimator->GetLocomotionBlend01() * 100.0F)
                                    .c_str());
                }
                Afire::Utf8String crossfadeHud;
                if (playerAnimator->IsCrossfading()) {
                    crossfadeHud = Afire::Utf8String(
                            std::format(
                                    " xf {:.0f}%",
                                    playerAnimator->GetCrossfadeBlend01() * 100.0F)
                                    .c_str());
                }
                Afire::Utf8String meleeHud;
                if (meleeHit != nullptr) {
                    meleeHud = Afire::Utf8String(
                            std::format(
                                    " melee:{} hits:{}",
                                    meleeHit->IsHitWindowActive() ? "ON" : "off",
                                    meleeHit->GetTotalHits())
                                    .c_str());
                }
                Afire::Utf8String rootMotionHud;
                if (rootMotion != nullptr) {
                    rootMotionHud = Afire::Utf8String(
                            std::format(
                                    " root:{}",
                                    rootMotion->IsInPlace() ? "off" : "on")
                                    .c_str());
                }
                Afire::Utf8String skeletonHud;
                if (skeletonDebugDraw != nullptr) {
                    skeletonHud = Afire::Utf8String(
                            std::format(
                                    " bones:{}",
                                    skeletonDebugDraw->IsEnabled() ? "on" : "off")
                                    .c_str());
                }
                animHud = Afire::Utf8String(
                        std::format(
                                " — {}/{} clip {} ({}) {} {} [{}]{}{}{}{}{}",
                                playerAnimator->GetClipIndex() + 1,
                                playerAnimator->GetClipCount(),
                                playerAnimator->GetClipIndex(),
                                clipName.CStr(),
                                loopLabel,
                                playerAnimator->IsClipFinished() ? "[finished]" : "",
                                driveLabel,
                                blendHud.CStr(),
                                crossfadeHud.CStr(),
                                meleeHud.CStr(),
                                rootMotionHud.CStr(),
                                skeletonHud.CStr())
                                .c_str());
            }
            helpHud.SetDetail(
                    std::format("{} — {}{}", modeLabel, characterAvatarHudName.CStr(), animHud.CStr()).c_str());
        }
        helpHud.Update(timing, context);
    }

void CharacterCameraDemo::Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context)
{
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        UpdateCharacterSkyTransform();
        scene.ApplySpatialPolicyFromFirstMatchingObject();
        const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;

        const Afire::Matrix4 proj =
                Afire::Matrix4::PerspectiveVulkan(Afire::DegreesToRadians(60.0F), aspect, 0.12F, 400.0F);
        const Afire::Matrix4 view = rig.ViewMatrix();
        const Afire::Matrix4 viewProj = proj * view;

        if (characterRoot != nullptr) {
            SetSkinnedMeshesUnderRootActive(
                    *characterRoot, rig.mode != Afire::CharacterCameraMode::FirstPerson);
        }
        world.GetSkinnedIkService().SetFallbackGroundHeight(rig.groundY);

        Afire::LitSceneSubmitOptions opts{};
        opts.WithDirectionalLight(
                        Afire::Vector3{0.38F, 0.82F, 0.35F}.Normalized(),
                        {1.0F, 0.97F, 0.9F},
                        0.92F)
                .WithAmbient({0.10F, 0.12F, 0.15F})
                .WithSceneForCulling(&scene);

        Afire::SceneRenderParams params{};
        world.Rendering().FillLit(context, viewProj, rig.CameraWorldPosition(), opts, params);
        params.punctualShadowsEnabled = false;

        if (skeletonDebugDraw != nullptr && skeletonDebugDraw->IsEnabled()) {
            Afire::Array<Afire::SceneDrawItem> debugDraws{};
            debugDraws.Reserve(64);
            skeletonDebugDraw->AppendSceneDraws(debugDraws);
            for (std::size_t di = 0; di < debugDraws.GetSize(); ++di) {
                params.draws.PushBack(debugDraws[di]);
            }
        }

        Afire::PaintUiCanvases(world, params, fbW, fbH);
        helpHud.PatchSceneRenderParams(params, world);
        context.SetSceneRenderParams(params);
    }

void CharacterCameraDemo::ApplyCharacterSkyVisuals()
{
        if (charSkyComp == nullptr || charSkyMesh == nullptr || charSkyMat == nullptr) {
            return;
        }
        charSkyComp->SetSkyMode(Afire::SceneSkyMode::Box);
        if (charSkyHasEquirect && skyEquirectTex) {
            charSkyComp->SetTint(Afire::Vector3::One);
            charSkyMesh->SetAlbedo(Afire::Vector3::One);
            charSkyMat->SetBaseColorTexture(skyEquirectTex);
        } else {
            charSkyComp->SetTint({0.22F, 0.34F, 0.58F});
            charSkyMesh->SetAlbedo(charSkyComp->GetTint());
            charSkyMat->SetBaseColorTexture(Afire::SharedPtr<Afire::Texture2D>{});
        }
    }

void CharacterCameraDemo::UpdateCharacterSkyTransform()
{
        if (skyTransform == nullptr) {
            return;
        }
        skyTransform->SetTranslation(rig.CameraWorldPosition());
        skyTransform->SetRotation(Afire::Quaternion::Identity);
        skyTransform->SetUniformScale(98.0F * kCharGroundLayoutScale);
    }

void CharacterCameraDemo::AddPointLight(
            Afire::GameWorld& w,
            Afire::Vector3 position,
            Afire::Vector3 color,
            float intensity,
            float range)
{
        Afire::GameObject* light = w.Entities().Create();
        light->GetName() = Afire::Utf8String("CharPointLight");
        Afire::TransformComponent* tr = light->AddComponent<Afire::TransformComponent>();
        tr->SetTranslation(position);
        light->AddComponent<Afire::PointLightComponent>(color, intensity, range)->SetCastsShadow(false);
        roots.PushBack(light);
    }

const Afire::SkinnedGltfAsset& CharacterCameraDemo::CachedAvatarAsset(const CharAvatarModel model) const noexcept {
    return model == CharAvatarModel::Fox ? foxAssetCached : cesiumAssetCached;
}

bool CharacterCameraDemo::IsAvatarAssetReady(const CharAvatarModel model) const noexcept {
    return model == CharAvatarModel::Fox ? foxAssetReady : cesiumAssetReady;
}

void CharacterCameraDemo::SpawnForestTrees(Afire::GameWorld& w) {
    Afire::Utf8String treeLargePath(AFIRE_ASSETS_DIR);
    treeLargePath.AppendUtf8("/models/Tree_1_C_Color1.gltf");
    Afire::Utf8String treeSmallPath(AFIRE_ASSETS_DIR);
    treeSmallPath.AppendUtf8("/models/Tree_3_A_Color1.gltf");

    Afire::GltfAsset treeLarge{};
    Afire::GltfAsset treeSmall{};
    (void)w.Assets().AwaitGltf(treeLargePath.CStr(), treeLarge);
    (void)w.Assets().AwaitGltf(treeSmallPath.CStr(), treeSmall);
    if (!treeLarge.mesh && !treeSmall.mesh) {
        std::println(
                std::cerr,
                "Afire: CharacterCamera — tree glTF not loaded from {} / {}",
                treeLargePath.CStr(),
                treeSmallPath.CStr());
        return;
    }

    if (treeLarge.PrimaryBaseColor()) {
        w.Assets().RegisterTexture(treeLarge.PrimaryBaseColor(), "afire/char/tree_large_basecolor");
    }
    if (treeSmall.PrimaryBaseColor()) {
        w.Assets().RegisterTexture(treeSmall.PrimaryBaseColor(), "afire/char/tree_small_basecolor");
    } else if (treeLarge.PrimaryBaseColor()) {
        w.Assets().RegisterTexture(treeLarge.PrimaryBaseColor(), "afire/char/tree_small_basecolor");
    }

    static constexpr CharTreeLayoutSpec kTreeLayouts[] = {
            {0.72F, 0.55F, 0.35F, 6.8F, true},
            {-0.68F, 0.58F, 1.85F, 6.2F, true},
            {0.64F, -0.22F, 2.65F, 7.0F, true},
            {-0.62F, -0.66F, 4.1F, 6.5F, true},
            {0.22F, 0.74F, 5.2F, 6.9F, true},
            {-0.28F, -0.72F, 0.9F, 6.4F, true},
            {0.58F, -0.62F, 3.4F, 6.6F, true},
            {-0.70F, 0.18F, 2.1F, 7.1F, true},
            {0.52F, -0.70F, 1.4F, 6.7F, true},
            {-0.16F, 0.76F, 3.8F, 6.3F, true},
            {0.48F, 0.38F, 0.35F, 6.8F, true},
            {-0.52F, 0.32F, 1.85F, 6.2F, true},
            {0.55F, -0.18F, 2.65F, 7.0F, true},
            {-0.44F, -0.46F, 4.1F, 6.5F, true},
            {0.18F, 0.58F, 5.2F, 6.9F, true},
            {-0.24F, -0.54F, 0.9F, 6.4F, true},
            {0.42F, -0.48F, 3.4F, 6.6F, true},
            {-0.58F, 0.12F, 2.1F, 7.1F, true},
            {0.34F, 0.16F, 1.2F, 3.6F, false},
            {-0.36F, 0.22F, 0.6F, 3.4F, false},
            {0.26F, -0.30F, 4.8F, 3.5F, false},
            {-0.22F, -0.26F, 3.1F, 3.3F, false},
            {0.38F, -0.10F, 2.4F, 3.7F, false},
            {-0.40F, -0.06F, 5.6F, 3.5F, false},
            {0.14F, 0.42F, 1.7F, 3.6F, false},
            {-0.30F, 0.48F, 0.2F, 3.4F, false},
            {0.50F, 0.06F, 3.9F, 3.8F, false},
            {-0.12F, 0.52F, 2.8F, 3.5F, false},
            {0.32F, -0.38F, 4.4F, 3.6F, false},
            {-0.46F, -0.32F, 1.5F, 3.7F, false},
            {0.44F, 0.62F, 2.2F, 3.5F, false},
            {-0.56F, 0.42F, 4.6F, 3.6F, false},
            {0.66F, 0.30F, 1.1F, 3.7F, false},
            {-0.34F, -0.60F, 3.3F, 3.4F, false},
            {0.10F, -0.50F, 5.0F, 3.8F, false},
            {-0.48F, -0.16F, 0.8F, 3.5F, false},
    };

    std::size_t spawned = 0;
    for (const CharTreeLayoutSpec& layout : kTreeLayouts) {
        const CharTreePlacement placement = MakeTreePlacement(layout);
        Afire::GltfAsset asset = placement.useLargeTree ? treeLarge : treeSmall;
        if (!asset.PrimaryBaseColor() && treeLarge.PrimaryBaseColor()) {
            asset.PrimaryMaterialMutable().baseColor = treeLarge.PrimaryBaseColor();
        }
        const char* name = placement.useLargeTree ? "CharTreeLarge" : "CharTreeSmall";
        if (SpawnCharacterCameraTree(w, roots, asset, placement, name) != nullptr) {
            ++spawned;
        }
    }

    std::println(
            std::cerr,
            "Afire: CharacterCamera — spawned {} trees (large mesh={}, small mesh={}, forest texture={})",
            spawned,
            treeLarge.mesh ? "ok" : "missing",
            treeSmall.mesh ? "ok" : "missing",
            (treeLarge.PrimaryBaseColor() || treeSmall.PrimaryBaseColor()) ? "ok" : "missing");
}

void CharacterCameraDemo::ApplyAvatarModel(const CharAvatarModel model) {
    if (!IsAvatarAssetReady(model) || characterRoot == nullptr || characterRootTr == nullptr) {
        return;
    }

    const Afire::SkinnedGltfAsset& asset = CachedAvatarAsset(model);
    const bool isFox = model == CharAvatarModel::Fox;
    activeAvatarModel = model;
    useSkinnedAvatar = true;

    humanModelBindFix = asset.bindUpAlignment.Normalized();
    humanModelYawOffset = isFox ? Afire::HalfPi : asset.bindFacingYawOffset + Afire::Pi;
    rig.characterFacingYawOffset = humanModelYawOffset;
    rig.characterRootBindOrientation = humanModelBindFix;

    Afire::Vector3 alignedMin{};
    Afire::Vector3 alignedMax{};
    bool haveBounds = false;
    float minAlignY = 0.0F;
    {
        const Afire::Array<Afire::SkinnedMesh::Vertex>& sv = asset.mesh->GetVertices();
        if (!sv.IsEmpty()) {
            haveBounds = true;
            bool first = true;
            for (std::size_t vi = 0; vi < sv.GetSize(); ++vi) {
                const Afire::Vector3 p = humanModelBindFix.RotateVector(sv[vi].position);
                if (first) {
                    alignedMin = p;
                    alignedMax = p;
                    minAlignY = p.y;
                    first = false;
                } else {
                    alignedMin.x = std::min(alignedMin.x, p.x);
                    alignedMin.y = std::min(alignedMin.y, p.y);
                    alignedMin.z = std::min(alignedMin.z, p.z);
                    alignedMax.x = std::max(alignedMax.x, p.x);
                    alignedMax.y = std::max(alignedMax.y, p.y);
                    alignedMax.z = std::max(alignedMax.z, p.z);
                    minAlignY = std::min(minAlignY, p.y);
                }
            }
        }
    }

    constexpr float kTargetHeightM = 1.75F;
    float sc = 0.04F;
    if (haveBounds) {
        const float h = std::max(1.0e-4F, alignedMax.y - alignedMin.y);
        sc = kTargetHeightM / h;
    }

    Afire::Vector3 visualLocalOffset{};
    if (haveBounds) {
        characterVisualFootOffsetY = -minAlignY * sc;
        visualLocalOffset = {
                -(alignedMin.x + alignedMax.x) * 0.5F * sc,
                characterVisualFootOffsetY,
                -(alignedMin.z + alignedMax.z) * 0.5F * sc};
    } else {
        characterVisualFootOffsetY = 0.0F;
    }

    if (haveBounds) {
        const float H = (alignedMax.y - alignedMin.y) * sc;
        rig.firstPersonEyeHeight = std::clamp(H * 0.88F, 1.4F, 1.95F);
        rig.firstPersonForwardNudge = std::clamp(H * 0.08F, 0.14F, 0.42F);
        rig.thirdPersonPivotHeight = std::clamp(H * 0.88F, 1.32F, 1.9F);
        rig.thirdPersonFocusAhead = std::clamp(H * 0.05F, 0.12F, 0.38F);
        rig.thirdPersonCameraLift = std::clamp(H * 0.12F, 0.35F, 0.68F);
    } else {
        rig.firstPersonEyeHeight = 1.68F;
        rig.firstPersonForwardNudge = 0.28F;
        rig.thirdPersonPivotHeight = 1.55F;
        rig.thirdPersonFocusAhead = 0.32F;
        rig.thirdPersonCameraLift = 0.5F;
    }

    characterAvatarHudName = isFox ? Afire::Utf8String("Khronos Fox")
                                   : Afire::Utf8String("Khronos CesiumMan robot");

    characterRootTr->SetUniformScale(1.0F);
    characterRootTr->SetRotation(
            (Afire::Quaternion::FromAxisAngle(
                     Afire::Vector3::UnitY, rig.characterVisualYaw + humanModelYawOffset)
             * humanModelBindFix)
                    .Normalized());

    if (characterVisual == nullptr) {
        characterVisual = characterRoot->GetWorld().Entities().Create();
        characterVisual->GetName() = Afire::Utf8String("PlayerVisual");
        characterVisual->SetParent(characterRoot);
        characterVisualTr = characterVisual->AddComponent<Afire::TransformComponent>();
        auto* visualTag = characterVisual->AddComponent<Afire::Character3DVisualComponent>();
        visualTag->SetBodyObject(characterRoot);
        characterSkinnedMesh = characterVisual->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);
        characterSkinnedMesh->SetSkeleton(asset.skeleton);
        charAnimFsm = characterVisual->AddComponent<Afire::Character3DAnimFsmComponent>();
        auto* animLayers = characterVisual->AddComponent<Afire::AnimationLayerStackComponent>();
        animLayers->ConfigureUpperBodyMaskFromSpine(*asset.skeleton, "spine");
        playerAnimator = characterVisual->AddComponent<Afire::AnimatorComponent>(
                asset.skeleton, asset.walkClipIndex, 1.0F);
    } else {
        characterSkinnedMesh->SetMesh(asset.mesh);
        characterSkinnedMesh->SetSkeleton(asset.skeleton);
        if (playerAnimator != nullptr) {
            playerAnimator->RetargetSkeleton(asset.skeleton, asset.walkClipIndex, 1.0F);
            playerAnimator->RestartCurrentClip();
        }
    }

    {
        Afire::Utf8String gltfPath(AFIRE_ASSETS_DIR);
        gltfPath.AppendUtf8(isFox ? "/models/Fox.glb" : "/models/CesiumMan.glb");
        Afire::GltfAssetBinder::ApplyMaterials(*characterVisual, asset, gltfPath.CStr());
    }

    if (characterVisualTr != nullptr) {
        characterVisualTr->SetUniformScale(sc);
        characterVisualTr->SetTranslation(visualLocalOffset);
        characterVisualTr->SetRotation(Afire::Quaternion::Identity);
    }

    Afire::AnimationLayerStackComponent* animLayers =
            characterVisual->GetComponent<Afire::AnimationLayerStackComponent>();
    if (animLayers == nullptr) {
        animLayers = characterVisual->AddComponent<Afire::AnimationLayerStackComponent>();
    }
    if (asset.skeleton) {
        animLayers->ConfigureUpperBodyMaskFromSpine(*asset.skeleton, "spine");
    }

    if (charAnimFsm != nullptr) {
        charAnimFsm->ClearManualClip();
        charAnimFsm->SetUseUpperBodyAttackOverlay(true);
        charAnimFsm->ConfigureLocomotionFromSkeleton(*asset.skeleton, asset.walkClipIndex);
        charAnimFsm->SetWalkSpeedThreshold(0.35F);
        charAnimFsm->SetRunSpeedThreshold(2.5F);
        charAnimFsm->SetLocomotionBlendEnabled(true);
        charAnimFsm->SetLocomotionDriverMode(Afire::LocomotionController::DriverMode::Directional);
        if (asset.skeleton) {
            const char* attackHint = isFox ? "run" : "walk";
            if (const std::int32_t attackIdx = asset.skeleton->FindClipIndexIfNameContains(attackHint); attackIdx >= 0) {
                charAnimFsm->SetAttackClip(static_cast<std::uint32_t>(attackIdx));
            }
        }
    }

    if (characterBody != nullptr && characterVisual != nullptr) {
        characterBody->SetVisualObject(characterVisual);
        if (auto* visualTag = characterVisual->GetComponent<Afire::Character3DVisualComponent>()) {
            visualTag->SetBodyObject(characterRoot);
        }
    }

    SetupMeleeCombatComponents(asset, isFox);
    SetupRootMotionComponent();
    SetupAttackSocketMarker();
    SetupSkeletonDebugDraw();
    SetupIkComponents(asset, isFox);
}

void CharacterCameraDemo::SetupIkComponents(const Afire::SkinnedGltfAsset& asset, const bool isFox) {
    if (characterVisual == nullptr || !asset.skeleton) {
        return;
    }
    if (footIk == nullptr) {
        footIk = characterVisual->AddComponent<Afire::FootIkComponent>();
    }
    if (aimIk == nullptr) {
        aimIk = characterVisual->AddComponent<Afire::AimIkComponent>();
    }
    if (isFox) {
        footIk->SetLeftFootPatterns("leftleg01", "leftleg02", "leftfoot");
        footIk->SetRightFootPatterns("rightleg01", "rightleg02", "rightfoot");
        footIk->SetRayOriginLift(0.12F);
        footIk->SetRayMaxDistance(0.85F);
    } else {
        footIk->SetLeftFootPatterns("hips", "", "leg_l");
        footIk->SetRightFootPatterns("hips", "", "leg_r");
        footIk->SetRayOriginLift(0.35F);
        footIk->SetRayMaxDistance(1.25F);
    }
    footIk->ConfigureFromSkeleton(*asset.skeleton);
    footIk->SetEnabled(false);
    footIk->SetWeight(0.85F);

    const char* spinePatterns[] = {"spine", "head"};
    aimIk->SetSpineJointPatterns(spinePatterns, 2);
    aimIk->ConfigureFromSkeleton(*asset.skeleton);
    aimIk->SetUseMainCamera(true);
    aimIk->SetWeight(0.55F);
    aimIk->SetEnabled(false);
}

void CharacterCameraDemo::SetupSkeletonDebugDraw() {
    if (characterVisual == nullptr) {
        return;
    }
    if (skeletonDebugDraw == nullptr) {
        skeletonDebugDraw = characterVisual->AddComponent<Afire::SkeletonDebugDrawComponent>();
    }
    skeletonDebugDraw->SetSourceObject(characterVisual);
    skeletonDebugDraw->SetLineColor({0.18F, 0.95F, 0.42F});
    skeletonDebugDraw->SetBoneThickness(0.007F);
    skeletonDebugDraw->SetJointMarkerScale(0.02F);
    skeletonDebugDraw->SetEnabled(false);
}

void CharacterCameraDemo::SetupAttackSocketMarker() {
    if (characterVisual == nullptr || !unitCubeAsset) {
        return;
    }
    if (attackSocketMarker == nullptr) {
        attackSocketMarker = characterVisual->GetWorld().Entities().Create();
        attackSocketMarker->GetName() = Afire::Utf8String("AttackSocketMarker");
        attackSocketMarker->SetParent(characterVisual);
        Afire::TransformComponent* markerTr = attackSocketMarker->AddComponent<Afire::TransformComponent>();
        markerTr->SetUniformScale(0.12F);
        attackSocketMarker->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{1.0F, 1.0F, 1.0F});
        if (Afire::MaterialComponent* markerMat = attackSocketMarker->AddComponent<Afire::MaterialComponent>()) {
            markerMat->SetTint(Afire::Vector3{1.0F, 0.82F, 0.18F});
            markerMat->SetEmissive(Afire::Vector3{1.0F, 0.7F, 0.12F}, 2.2F);
        }
        roots.PushBack(attackSocketMarker);
    }
    if (attackSocket == nullptr) {
        attackSocket = characterVisual->AddComponent<Afire::AttachmentSocketComponent>();
    }
    attackSocket->SetSourceObject(characterVisual);
    attackSocket->SetAttachedObject(attackSocketMarker);
    if (!attackSocket->SetJointByNamePattern("head")) {
        attackSocket->SetJointByNamePattern("hip");
    }
    attackSocket->SetLocalOffset({0.0F, 0.12F, 0.42F});
    attackSocket->SetEnabled(true);
}

void CharacterCameraDemo::SetupRootMotionComponent() {
    if (characterRoot == nullptr || characterVisual == nullptr) {
        return;
    }
    if (rootMotion == nullptr) {
        rootMotion = characterRoot->AddComponent<Afire::RootMotionComponent>();
    }
    rootMotion->SetAnimatorObject(characterVisual);
    rootMotion->SetApplyTarget(characterRoot);
    rootMotion->SetFacingObject(characterRoot);
    rootMotion->UsePatternMotionJointResolver();
    rootMotion->SetTranslationMask(Afire::RootMotionTranslationMask::XZ);
    rootMotion->SetInPlace(true);
    rootMotion->SetEnabled(true);
    if (characterVisualTr != nullptr) {
        rootMotion->SetSkeletonSpaceScale(characterVisualTr->GetLocalTransform().scale.x);
    }
    if (characterBody != nullptr) {
        characterBody->WireRootMotion(*rootMotion);
    }
}

void CharacterCameraDemo::SpawnMeleeTrainingDummies(Afire::GameWorld& w) {
    if (meleeTargets.GetSize() > 0 || !unitCubeAsset) {
        return;
    }
    const Afire::Vector3 positions[] = {
            Afire::Vector3{2.2F, 0.0F, -2.0F},
            Afire::Vector3{-2.2F, 0.0F, -3.5F},
    };
    for (std::size_t i = 0; i < 2; ++i) {
        Afire::GameObject* dummy = w.Entities().Create();
        dummy->GetName() = Afire::Utf8String(i == 0 ? "MeleeDummyA" : "MeleeDummyB");
        Afire::TransformComponent* tr = dummy->AddComponent<Afire::TransformComponent>();
        tr->SetTranslation(positions[i]);
        tr->SetUniformScale(1.0F);
        dummy->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.85F, 1.75F, 0.85F});
        if (auto* enemyLayer = dummy->AddComponent<Afire::PhysicsLayer3DComponent>()) {
            enemyLayer->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));
            enemyLayer->SetMaskBits(
                    Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player)
                    | Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));
        }
        if (Afire::MaterialComponent* mat = dummy->AddComponent<Afire::MaterialComponent>()) {
            mat->SetTint(Afire::Vector3(0.82F, 0.28F, 0.24F));
            mat->SetRoughness(0.62F);
        }
        Afire::HealthComponent* hp = dummy->AddComponent<Afire::HealthComponent>(100.0F);
        auto* hurtbox = dummy->AddComponent<Afire::Hurtbox3DComponent>();
        hurtbox->SetRadius(0.6F);
        hurtbox->SetLocalOffset({0.0F, 0.9F, 0.0F});
        hurtbox->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));
        hurtbox->SetMaskBits(
                Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player)
                | Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Projectile));
        dummy->AddComponent<Afire::DamageableComponent>();
        dummy->AddComponent<Afire::CombatHurtFlash3DComponent>();
        if (auto* enemyTeam = dummy->AddComponent<Afire::GameplayTeamComponent>()) {
            enemyTeam->SetTeamId(2);
        }
        hp->SetOnDeath([](Afire::GameObject& self, Afire::GameObject* /*instigator*/) {
            if (Afire::TransformComponent* t = self.GetComponent<Afire::TransformComponent>()) {
                t->SetUniformScale(0.65F);
            }
            if (Afire::MaterialComponent* m = self.GetComponent<Afire::MaterialComponent>()) {
                m->SetTint(Afire::Vector3(0.25F, 0.25F, 0.28F));
            }
        });
        roots.PushBack(dummy);
        meleeTargets.PushBack(dummy);
    }
    if (meleeHit != nullptr) {
        meleeHit->ClearTargets();
        for (std::size_t i = 0; i < meleeTargets.GetSize(); ++i) {
            meleeHit->AddTarget(meleeTargets[i]);
        }
    }
}

void CharacterCameraDemo::SetupMeleeCombatComponents(const Afire::SkinnedGltfAsset& asset, const bool isFox) {
    if (characterVisual == nullptr || !asset.skeleton) {
        return;
    }
    if (animEventReceiver == nullptr) {
        animEventReceiver = characterVisual->AddComponent<Afire::AnimationEventReceiverComponent>();
    }
    animEventReceiver->ImportFromSkeleton(*asset.skeleton);

    if (meleeHit == nullptr) {
        meleeHit = characterVisual->AddComponent<Afire::AnimationMeleeHitComponent>();
        meleeHit->SetFacingObject(characterRoot);
        meleeHit->SetOriginLocalOffset({0.0F, 1.1F, 0.15F});
        meleeHit->SetTraceDistance(isFox ? 2.0F : 2.4F);
        meleeHit->SetDamagePerHit(34.0F);
        meleeHit->SetWorldHurtboxQueryEnabled(true);
        meleeHit->SetKnockbackMeters(0.25F);
        Afire::PhysicsQueryFilter3D meleeFilter{};
        meleeFilter.queryCategoryBits = Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player);
        meleeFilter.queryMaskBits = Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy);
        meleeFilter.hitSolids = true;
        meleeFilter.hitTriggers = true;
        meleeHit->SetQueryFilter(meleeFilter);
    }
    meleeHit->ClearTargets();
    for (std::size_t i = 0; i < meleeTargets.GetSize(); ++i) {
        meleeHit->AddTarget(meleeTargets[i]);
    }
}

}  // namespace Afire
