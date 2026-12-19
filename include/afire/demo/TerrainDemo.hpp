#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/DemoMode.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"

#include <cstdio>

namespace Afire {

class TerrainDemo {
public:
    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);


    void Unload(Afire::GameWorld& w);


    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context);


    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);


private:
    void AddPointLight(
            Afire::GameWorld& w,
            Afire::Vector3 position,
            Afire::Vector3 color,
            float intensity,
            float range);


    Afire::Array<Afire::GameObject*> roots{};
    Afire::FlyCamera camera{};
    Afire::SharedPtr<Afire::Texture2D> groundTex;
    Afire::SharedPtr<Afire::Mesh> unitCubeAsset;
    Afire::GameObject* terrainObject = nullptr;
    Afire::TerrainComponent* terrainComp = nullptr;
    Afire::GameObject* editCursorObject = nullptr;
    Afire::TransformComponent* editCursorTransform = nullptr;
    Afire::MaterialComponent* editCursorMaterial = nullptr;
    Afire::GameObject* markerObject = nullptr;
    DemoHelpHud helpHud{};

};

}  // namespace Afire
