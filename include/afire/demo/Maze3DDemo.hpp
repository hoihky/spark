#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/DemoProceduralSound.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "afire/ecs/components/animation/Character3DAnimFsmComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/lighting/PointLightComponent.hpp"
#include "afire/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/components/rendering/SkyComponent.hpp"
#include "afire/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "afire/ecs/components/ai/AiAgentComponent.hpp"
#include "afire/ecs/components/ai/NavMeshAgentComponent.hpp"
#include "afire/ecs/components/ai/PatrolPathComponent.hpp"
#include "afire/ecs/components/ai/PerceptionSensorComponent.hpp"
#include "afire/ecs/components/ai/PerceptionSensorComponent.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/scene/core/Scene.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace Afire {

/**
 * Procedural maze on XZ (Y up): static box walls (brick texture), wide corridors (~one cell ≈
 * <c>kCellWorld</c> meters per corridor cell), HDR sky, skinned human (CesiumMan / Fox),
 * <c>PhysicsSubsystem::Simulate3D</c> torso sphere vs static boxes, gems, first-person camera.
 */
class Maze3DDemo {
public:
    static constexpr int kMazeW = 55;
    static constexpr int kMazeH = 39;
    /** One grid step in world meters; empty cell width ≈ this (walkable corridor span). */
    static constexpr float kCellWorld = 6.0F;

    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);


    void Unload(Afire::GameWorld& w);


    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world);


    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);


private:
    void ApplyMazeSkyVisuals();


    void UpdateMazeSkyTransform();

    struct WallTorch {
        Afire::PointLightComponent* light = nullptr;
        float phase = 0.0F;
        float baseIntensity = 2.8F;
    };

    Afire::Array<Afire::GameObject*> roots{};
    Afire::Array<Afire::GameObject*> gemObjects{};
    Afire::Array<Afire::Vector3> gemBasePositions{};
    Afire::Array<WallTorch> wallTorches{};
    Afire::SharedPtr<Afire::Mesh> unitCubeAsset{};
    Afire::SharedPtr<Afire::Mesh> groundAsset{};
    Afire::SharedPtr<Afire::Texture2D> wallBrickTex{};
    Afire::SharedPtr<Afire::Mesh> skyBoxMesh{};
    Afire::SharedPtr<Afire::Texture2D> skyEquirectTex{};
    bool mazeSkyHasEquirect = false;
    Afire::GameObject* mazeSkyObject = nullptr;
    Afire::TransformComponent* mazeSkyTransform = nullptr;
    Afire::MeshComponent* mazeSkyMeshComp = nullptr;
    Afire::SkyComponent* mazeSkyComp = nullptr;
    Afire::MaterialComponent* mazeSkyMat = nullptr;

    int wallCount = 0;
    Afire::GameObject* playerGo = nullptr;
    Afire::TransformComponent* playerTr = nullptr;
    Afire::Rigidbody3DComponent* playerRb = nullptr;
    Afire::AnimatorComponent* playerAnimator = nullptr;
    Afire::Character3DAnimFsmComponent* playerCharAnimFsm = nullptr;
    bool useHumanAvatar = false;
    float humanModelYawOffset = 0.0F;
    Afire::Quaternion humanModelBindFix{Afire::Quaternion::Identity};
    Afire::Utf8String characterAvatarHudName{};

    Afire::GameObject* patrolPathGo = nullptr;
    Afire::GameObject* guardGo = nullptr;
    Afire::PerceptionSensorComponent* guardPerception = nullptr;
    DemoHelpHud helpHud{};
    int gemsCollected = 0;
    int gemsTotal = 0;
    int emissiveTorchCount = 0;
    float sceneTime = 0.0F;
    float mazeOriginX = 0.0F;
    float mazeOriginZ = 0.0F;
    Afire::CharacterCameraRig rig{};
    PhysicsSubsystem physics{};

    Afire::SoundEngine* audioEngine = nullptr;

};

}  // namespace Afire
