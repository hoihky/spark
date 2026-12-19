#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/demo/DemoProceduralSound.hpp"
#include "afire/demo/DemoGuiFrame.hpp"
#include "afire/ecs/components/ui/UiCanvasComponent.hpp"
#include "afire/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/physics/3d/PhysicsMaterial3DComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/lighting/PointLightComponent.hpp"
#include "afire/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "afire/ecs/components/rendering/SkyComponent.hpp"
#include "afire/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "afire/ecs/components/physics/3d/SpringJoint3DComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/render/scene/SceneGroundExtent.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/ui/runtime/UiScene.hpp"
#include "afire/ui/runtime/UiSystem.hpp"
#include "afire/ui/afire/AfireUiControlsFactory.hpp"
#include "afire/ui/afire/UiChild.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace Afire {

class IEngineContext;
struct SceneRenderParams;

/**
 * First-person fly camera, static ground + boxes, one dynamic sphere, and <c>PhysicsMaterial3DComponent</c> on
 * surfaces.
 */
class PhysicsBallThrow3DDemo {
public:
    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);
    void Unload(Afire::GameWorld& w);
    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world);
    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);

private:
    void BuildRetainedUi(Afire::GameWorld& world);
    void ApplyTuningFromGui() noexcept;
    void ApplyCubeBounciness(const float tIn) noexcept;
    void ApplyCubeMassScale(const float massKg) noexcept;

    Afire::Array<Afire::GameObject*> roots{};
    Afire::Array<Afire::GameObject*> cubeObjects{};
    Afire::Array<bool> cubeRubber{};
    Afire::FlyCamera camera{};
    Afire::SharedPtr<Afire::Mesh> skyMesh;
    Afire::SharedPtr<Afire::Mesh> groundMesh;
    Afire::SharedPtr<Afire::Mesh> cubeMesh;
    Afire::SharedPtr<Afire::Mesh> ballMesh;
    Afire::Rigidbody3DComponent* ballRb = nullptr;
    Afire::TransformComponent* ballTr = nullptr;
    Afire::Rigidbody3DComponent* pendulumBobRb = nullptr;
    Afire::GameObject* uiRoot = nullptr;
    Afire::UiCanvasComponent* uiCanvas = nullptr;
    float guiGravityY = -9.81F;
    float guiBallMass = 0.62F;
    float guiThrow = 12.0F;
    float guiCubeBounce = 0.48F;
    float guiCubeMass = 95.0F;
    DemoHelpHud helpHud{};
    PhysicsSubsystem physics{};
};

}  // namespace Afire
