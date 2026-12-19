#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/scene/core/Scene.hpp"

namespace Afire {

class Scene;

/**
 * Tour of Afire 3D physics: queries, triggers (stay + layers), contact hooks, carry/handoff,
 * dynamic CCD, fixed step, and replay buffer.
 */
class PhysicsShowcase3DDemo {
public:
    void Load(GameWorld& world, IEngineContext& context);
    void Unload(GameWorld& world);
    void Simulate(const FrameTiming& timing, IEngineContext& context, GameWorld& world, Scene& scene);
    void Render(Scene& scene, GameWorld& world, IEngineContext& context);

private:
    void SpawnFastProjectile(GameWorld& world);
    void TryToggleCarry(GameWorld& world);
    void TryRaycastPick(IEngineContext& context, GameWorld& world, Scene& scene, int frameIndex);
    void UpdateCarrierAnchor() noexcept;
    void UpdateHelpDetail();

    Array<GameObject*> roots{};
    Array<GameObject*> projectiles{};
    FlyCamera camera{};
    PhysicsSubsystem physics{};
    DemoHelpHud helpHud{};

    SharedPtr<Mesh> skyMesh;
    SharedPtr<Mesh> groundMesh;
    SharedPtr<Mesh> cubeMesh;
    SharedPtr<Mesh> ballMesh;

    GameObject* player = nullptr;
    CharacterController3DComponent* playerController = nullptr;
    TransformComponent* playerTransform = nullptr;
    GameObject* crate = nullptr;
    GameObject* carrierAnchor = nullptr;
    TriggerVolume3DComponent* goalTrigger = nullptr;

    int goalStayTicks = 0;
    int lastPickFrame = -1;
    Utf8String lastPickName{};

    bool useFixedStep = true;
    bool recordingReplay = false;

    Utf8String helpDetailLine{};
};

}  // namespace Afire
