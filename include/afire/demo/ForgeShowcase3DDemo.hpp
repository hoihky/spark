#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/forge/ForgeModelingSubsystem.hpp"
#include "afire/scene/core/Scene.hpp"

namespace Afire {

/**
 * AfireForge showcase: ForgeLang → skinned glb → spawn via <c>ForgeModelingSubsystem</c>.
 */
class ForgeShowcase3DDemo {
public:
    void Load(GameWorld& world, IEngineContext& context);
    void Unload(GameWorld& world);
    void Simulate(const FrameTiming& timing, IEngineContext& context, GameWorld& world, Scene& scene);
    void Render(Scene& scene, GameWorld& world, IEngineContext& context);

private:
    ForgeModelingSubsystem forge{};
    DemoHelpHud helpHud{};
    FlyCamera camera{};
    Array<GameObject*> roots{};
    bool spawned = false;
};

}  // namespace Afire
