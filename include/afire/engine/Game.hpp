#pragma once

#include "afire/engine/IGame.hpp"
#include "afire/engine/ISceneProvider.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/core/world/WorldSimulation.hpp"

namespace Afire {

/**
 * Optional base with empty hooks — override only what you need (Open/Closed for typical games).
 * Owns a Scene (graph + mesh assets) for simulation and rendering.
 */
class Game : public IGame, public ISceneProvider {
public:
    [[nodiscard]] Scene* TryGetOwnedScene() noexcept override { return &scene; }

    [[nodiscard]] Scene& GetScene() noexcept override { return scene; }
    [[nodiscard]] const Scene& GetScene() const noexcept override { return scene; }

    [[nodiscard]] GameWorld& GetWorld() noexcept { return scene.GetWorld(); }
    [[nodiscard]] const GameWorld& GetWorld() const noexcept { return scene.GetWorld(); }

    void OnAttach(IEngineContext& /*context*/) override {}
    void OnDetach() override {}
    /** Component OnUpdate, VFX pump, and spatial audio — call from `OnUpdate` after game rules that must run first. */
    void OnUpdate(const FrameTiming& timing, IEngineContext& context) override {
        GetWorld().Simulation().RunDefaultSlice(timing, context);
    }
    void OnRender(IRenderFrame& /*frame*/, IEngineContext& /*context*/) override {}

protected:
    Scene scene;
};

}  // namespace Afire
