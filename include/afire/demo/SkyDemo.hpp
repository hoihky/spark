#pragma once

#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/DemoMode.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/rendering/PostProcessVolumeComponent.hpp"

namespace Afire {

/** Vertical FOV (degrees) for sky demo projection — must match PerspectiveVulkan in Render(). */
constexpr float kSkyDemoFovYDeg = 60.0F;

/** Fly-camera HDR sky showcase (box / dome / plane) with lit ground and directional shadows. */
class SkyDemo {
public:
    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);


    void Unload(Afire::GameWorld& w);


    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context);


    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);


private:
    void ApplySkyModeVisuals();


    void UpdateSkyTransform(int fbW, int fbH);


    Afire::Array<Afire::GameObject*> roots{};
    Afire::FlyCamera camera{};
    int skyModeIndex = 0;

    Afire::SharedPtr<Afire::Mesh> skyBoxMesh;
    Afire::SharedPtr<Afire::Mesh> skyPlaneMesh;
    Afire::SharedPtr<Afire::Mesh> groundAsset;
    Afire::SharedPtr<Afire::Mesh> unitCubeAsset;
    Afire::SharedPtr<Afire::Texture2D> skyEquirectTex;
    Afire::SharedPtr<Afire::Texture2D> groundDiffTex;
    bool skyHasEquirect = false;
    Afire::Utf8String skySourceLabel{};

    Afire::GameObject* groundObject = nullptr;
    Afire::GameObject* skyObject = nullptr;
    Afire::TransformComponent* skyTransform = nullptr;
    Afire::MeshComponent* skyMesh = nullptr;
    Afire::SkyComponent* sky = nullptr;
    Afire::MaterialComponent* skyMat = nullptr;
    Afire::PostProcessVolumeComponent* postVolume = nullptr;
    DemoHelpHud helpHud{};
    int skyLastFbW = 0;
    int skyLastFbH = 0;
    float sceneTime = 0.0F;
    bool ssaoEnabled = true;
};


}  // namespace Afire
