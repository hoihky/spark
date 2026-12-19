#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/ecs/components/animation/Character3DAnimFsmComponent.hpp"
#include "afire/ecs/components/animation/AnimationEventReceiverComponent.hpp"
#include "afire/ecs/components/animation/AnimationMeleeHitComponent.hpp"
#include "afire/ecs/components/animation/AimIkComponent.hpp"
#include "afire/ecs/components/animation/AttachmentSocketComponent.hpp"
#include "afire/ecs/components/animation/FootIkComponent.hpp"
#include "afire/ecs/components/animation/RootMotionComponent.hpp"
#include "afire/ecs/components/animation/SkeletonDebugDrawComponent.hpp"
#include "afire/ecs/components/gameplay/DamageableComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/character/Character3DBodyComponent.hpp"
#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"

namespace Afire {

enum class CharAvatarModel : std::uint8_t {
    Fox,
    CesiumMan,
};

class CharacterCameraDemo {
public:
    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);


    void Unload(Afire::GameWorld& w);


    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context);


    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);


private:
    void ApplyCharacterSkyVisuals();


    void UpdateCharacterSkyTransform();


    void AddPointLight(
            Afire::GameWorld& w,
            Afire::Vector3 position,
            Afire::Vector3 color,
            float intensity,
            float range);

    void ApplyAvatarModel(CharAvatarModel model);

    void SpawnForestTrees(Afire::GameWorld& w);

    void SpawnMeleeTrainingDummies(Afire::GameWorld& w);

    void SetupMeleeCombatComponents(const Afire::SkinnedGltfAsset& asset, bool isFox);

    void SetupRootMotionComponent();

    void SetupAttackSocketMarker();

    void SetupSkeletonDebugDraw();

    void SetupIkComponents(const Afire::SkinnedGltfAsset& asset, bool isFox);

    [[nodiscard]] const Afire::SkinnedGltfAsset& CachedAvatarAsset(CharAvatarModel model) const noexcept;

    [[nodiscard]] bool IsAvatarAssetReady(CharAvatarModel model) const noexcept;

    Afire::Array<Afire::GameObject*> roots{};
    Afire::CharacterCameraRig rig{};
    Afire::SharedPtr<Afire::Mesh> groundAsset;
    Afire::SharedPtr<Afire::Mesh> unitCubeAsset;
    Afire::SharedPtr<Afire::Texture2D> groundDiffTex;
    Afire::SharedPtr<Afire::Mesh> skyBoxMesh;
    Afire::SharedPtr<Afire::Texture2D> skyEquirectTex;
    bool charSkyHasEquirect = false;
    Afire::TransformComponent* skyTransform = nullptr;
    Afire::MeshComponent* charSkyMesh = nullptr;
    Afire::SkyComponent* charSkyComp = nullptr;
    Afire::MaterialComponent* charSkyMat = nullptr;
    Afire::GameObject* characterRoot = nullptr;
    Afire::TransformComponent* characterRootTr = nullptr;
    Afire::GameObject* characterVisual = nullptr;
    Afire::TransformComponent* characterVisualTr = nullptr;
    Afire::AnimatorComponent* playerAnimator = nullptr;
    Afire::Character3DAnimFsmComponent* charAnimFsm = nullptr;
    Afire::AnimationEventReceiverComponent* animEventReceiver = nullptr;
    Afire::AnimationMeleeHitComponent* meleeHit = nullptr;
    Afire::RootMotionComponent* rootMotion = nullptr;
    Afire::AttachmentSocketComponent* attackSocket = nullptr;
    Afire::SkeletonDebugDrawComponent* skeletonDebugDraw = nullptr;
    Afire::FootIkComponent* footIk = nullptr;
    Afire::AimIkComponent* aimIk = nullptr;
    Afire::GameObject* attackSocketMarker = nullptr;
    Afire::Array<Afire::GameObject*> meleeTargets{};
    Afire::SkinnedMeshComponent* characterSkinnedMesh = nullptr;
    CharAvatarModel activeAvatarModel = CharAvatarModel::Fox;
    Afire::SkinnedGltfAsset foxAssetCached{};
    Afire::SkinnedGltfAsset cesiumAssetCached{};
    bool foxAssetReady = false;
    bool cesiumAssetReady = false;
    bool useSkinnedAvatar = false;
    /** Local Y on @ref characterVisual so bind-pose feet sit on the parent origin (ground). */
    float characterVisualFootOffsetY = 0.0F;
    /** Extra Y rotation if the glTF forward axis does not match movement (+Z forward in world). */
    float humanModelYawOffset = 0.0F;
    /** Bind-pose upright correction (e.g. Z-up mesh) composed after yaw each frame. */
    Afire::Quaternion humanModelBindFix;
    Afire::Utf8String characterAvatarHudName{};
    Afire::CharacterController3DComponent* characterController = nullptr;
    Afire::Character3DBodyComponent* characterBody = nullptr;
    Afire::PhysicsSubsystem characterPhysics{};
    DemoHelpHud helpHud{};
    Afire::SoundEngine* audioEngine = nullptr;

};

}  // namespace Afire
