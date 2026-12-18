#pragma once

#include "spark/demo/DemoHelpHud.hpp"
#include "spark/demo/ShellDemoInternalIncludes.hpp"
#include "spark/forge/ForgeModelingSubsystem.hpp"
#include "spark/scene/core/Scene.hpp"

namespace Spark {

/**
 * SparkForge showcase: ForgeLang → skinned glb → spawn via <c>ForgeModelingSubsystem</c>.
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

}  // namespace Spark
