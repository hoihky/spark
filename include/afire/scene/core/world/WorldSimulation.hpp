#pragma once

#include "afire/ai/AiSubsystem.hpp"
#include "afire/audio/SoundSubsystem.hpp"
#include "afire/core/SimulationRng.hpp"
#include "afire/scene/core/world/WorldView.hpp"
#include "afire/scene/vfx/VfxSubsystem.hpp"

#if AFIRE_HAS_GAMEPLAY
#include "afire/gameplay/GameplaySubsystem.hpp"
#endif

namespace Afire {

class IEngineContext;
struct FrameTiming;

/** Per-frame simulation: components, VFX, audio, AI. */
class WorldSimulation final : public WorldView {
public:
    using WorldView::WorldView;

    void UpdateComponents(const FrameTiming& timing, IEngineContext& context) {
        hostWorld.UpdateGameObjects(timing, context);
    }

    void ProcessVfx() { hostWorld.GetVfxSubsystem().Process(hostWorld); }

    void ProcessAudio(IEngineContext& context) { SoundSubsystem::ProcessFrame(hostWorld, context); }

    void RunAi(const FrameTiming& timing, IEngineContext& context) {
        AiSubsystem::RunFrame(hostWorld, timing, context);
    }

    void RunDefaultSlice(const FrameTiming& timing, IEngineContext& context) {
        UpdateComponents(timing, context);
        ProcessVfx();
        ProcessAudio(context);
    }

    /** Seedable simulation RNG (encounters, loot rolls). Same instance as <c>GameWorld::GetSimulationRng</c>. */
    [[nodiscard]] SimulationRng& Rng() noexcept { return hostWorld.GetSimulationRng(); }
    [[nodiscard]] const SimulationRng& Rng() const noexcept { return hostWorld.GetSimulationRng(); }

    /** Flushes pending entity destroys after 2D physics. No-op when <c>AFIRE_HAS_GAMEPLAY</c> is 0. Call after <c>Physics().Simulate2D</c>. */
    void RunGameplaySlice() noexcept {
#if AFIRE_HAS_GAMEPLAY
        GameplaySubsystem::AfterPhysics2D(hostWorld);
#else
        (void)hostWorld;
#endif
    }
};

}  // namespace Afire
