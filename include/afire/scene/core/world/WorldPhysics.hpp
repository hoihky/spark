#pragma once

#include "afire/engine/FrameTiming.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/scene/core/world/WorldView.hpp"

namespace Afire {

/** Physics stepping bound to a world + subsystem pair. */
class WorldPhysics final : public WorldView {
public:
    WorldPhysics(GameWorld& world, PhysicsSubsystem& physics) noexcept
        : WorldView(world)
        , physicsSubsystem(physics) {}

    void Simulate2D(const FrameTiming& timing) { physicsSubsystem.Simulate2D(hostWorld, timing); }

    void Simulate3D(const FrameTiming& timing) { physicsSubsystem.Simulate3D(hostWorld, timing); }

    void SimulateAll3D(const FrameTiming& timing) { physicsSubsystem.SimulateAll3D(hostWorld, timing); }

    /** Exactly one fixed 3D rigidbody step (game-owned clock). */
    void Step3D(const float fixedDt) { physicsSubsystem.Step3D(hostWorld, fixedDt); }

    /** Fixed tick: rigidbodies + characters + triggers with <c>fixedDt</c>. */
    void StepAll3D(const float fixedDt) { physicsSubsystem.StepAll3D(hostWorld, fixedDt); }

    void SimulateCharacters2D(const FrameTiming& timing) {
        physicsSubsystem.SimulateCharacterControllers2D(hostWorld, timing);
    }

    void SimulateCharacters3D(const FrameTiming& timing) {
        physicsSubsystem.SimulateCharacterControllers3D(hostWorld, timing);
    }

    void SimulateTriggers2D(const FrameTiming& timing) {
        physicsSubsystem.SimulateTriggerVolumes2D(hostWorld, timing);
    }

    void SimulateTriggers3D(const FrameTiming& timing) {
        physicsSubsystem.SimulateTriggerVolumes3D(hostWorld, timing);
    }

    [[nodiscard]] PhysicsSubsystem& Subsystem() noexcept { return physicsSubsystem; }
    [[nodiscard]] const PhysicsSubsystem& Subsystem() const noexcept { return physicsSubsystem; }

private:
    PhysicsSubsystem& physicsSubsystem;
};

}  // namespace Afire