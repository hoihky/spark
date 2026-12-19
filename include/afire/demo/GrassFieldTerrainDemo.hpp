#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"

namespace Afire {

class GrassFieldComponent;

/** F2 grass chunks on procedural terrain (new demo; does not modify existing foliage meadow). */
class GrassFieldTerrainDemo {
public:
    void Load(GameWorld& world, IEngineContext& context);
    void Unload(GameWorld& world);
    void Simulate(const FrameTiming& timing, IEngineContext& context);
    void Render(Scene& scene, GameWorld& world, IEngineContext& context);

private:
    FlyCamera camera{};
    float sceneTime = 0.0F;
    DemoHelpHud helpHud{};
    Array<GameObject*> roots{};
    GameObject* windEnvironmentObject = nullptr;
    GameObject* viewTargetObject = nullptr;
    GrassFieldComponent* grassFieldComponent = nullptr;
};

}  // namespace Afire
