#pragma once

#include "spark/gameplay/fps/FpsCampaignSession.hpp"

namespace Spark {

class GameWorld;
class IEngineContext;
class Scene;
struct FrameTiming;

/** Spark shell entry for the FPS campaign session. */
class FpsCampaign3DDemo {
public:
    void Load(GameWorld& world, IEngineContext& context) { session.Start(world, context); }
    void Unload(GameWorld& world) { session.Shutdown(world); }
    void Simulate(const FrameTiming& timing, IEngineContext& context, GameWorld& world, Scene& scene) {
        session.TickSimulation(timing, context, world, scene);
    }
    void Render(Scene& scene, GameWorld& world, IEngineContext& context) {
        session.SubmitFrame(scene, world, context);
    }

private:
    FpsCampaignSession session{};
};

}  // namespace Spark