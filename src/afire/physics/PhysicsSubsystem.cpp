#include "afire/physics/PhysicsSubsystem.hpp"

#include "afire/scene/core/GameWorld.hpp"

namespace Afire {

void PhysicsSubsystem::SetBroadPhaseCellSize2D(const float cellWorldSize) noexcept {
    world2D.SetBroadPhaseCellSize(cellWorldSize);
    queries2D.SetCellWorldSize(cellWorldSize);
    characterController2D.GetSettings().broadPhaseCellSize = cellWorldSize;
}

void PhysicsSubsystem::Simulate2D(GameWorld& world, const FrameTiming& timing) {
    world.BeginDeferredDestroyScope();
    characterController2D.GetSettings().broadPhaseCellSize = world2D.GetBroadPhaseCellSize();
    characterController2D.Prepare(world, timing);
    queries2D.SetCellWorldSize(world2D.GetBroadPhaseCellSize());
    world2D.Simulate(world, timing);
    characterController2D.Finalize(world, timing);
    triggerVolumes2D.Simulate(world, timing);
    world.EndDeferredDestroyScope();
    world.FlushPendingDestroyGameObjects();
}

void PhysicsSubsystem::SimulateCharacterControllers2D(GameWorld& world, const FrameTiming& timing) {
    characterController2D.Prepare(world, timing);
    characterController2D.Finalize(world, timing);
}

void PhysicsSubsystem::SimulateTriggerVolumes2D(GameWorld& world, const FrameTiming& timing) {
    triggerVolumes2D.Simulate(world, timing);
}

void PhysicsSubsystem::Simulate3D(GameWorld& world, const FrameTiming& timing) {
    world.BeginDeferredDestroyScope();
    queries3D.SetCellWorldSize(world3D.GetBroadPhaseCellSize());
    world3D.Simulate(world, timing);
    world.EndDeferredDestroyScope();
    world.FlushPendingDestroyGameObjects();
}

void PhysicsSubsystem::SimulateCharacterControllers3D(GameWorld& world, const FrameTiming& timing) {
    characterController3D.Simulate(world, timing);
}

void PhysicsSubsystem::SimulateTriggerVolumes3D(GameWorld& world, const FrameTiming& timing) {
    triggerVolumes3D.Simulate(world, timing);
}

void PhysicsSubsystem::SimulateAll3D(GameWorld& world, const FrameTiming& timing) {
    world.BeginDeferredDestroyScope();
    queries3D.SetCellWorldSize(world3D.GetBroadPhaseCellSize());
    world3D.Simulate(world, timing);
    characterController3D.Simulate(world, timing);
    triggerVolumes3D.Simulate(world, timing);
    world.EndDeferredDestroyScope();
    world.FlushPendingDestroyGameObjects();
}

void PhysicsSubsystem::Step3D(GameWorld& world, const float fixedDt) {
    if (fixedDt <= 0.0F) {
        return;
    }
    world.BeginDeferredDestroyScope();
    queries3D.SetCellWorldSize(world3D.GetBroadPhaseCellSize());
    world3D.Step(world, fixedDt);
    world.EndDeferredDestroyScope();
    world.FlushPendingDestroyGameObjects();
}

void PhysicsSubsystem::StepAll3D(GameWorld& world, const float fixedDt) {
    if (fixedDt <= 0.0F) {
        return;
    }
    FrameTiming stepTiming{};
    stepTiming.deltaTimeSeconds = fixedDt;
    world.BeginDeferredDestroyScope();
    queries3D.SetCellWorldSize(world3D.GetBroadPhaseCellSize());
    world3D.Step(world, fixedDt);
    characterController3D.Simulate(world, stepTiming);
    triggerVolumes3D.Simulate(world, stepTiming);
    world.EndDeferredDestroyScope();
    world.FlushPendingDestroyGameObjects();
}

bool PhysicsSubsystem::PlaybackPhysics3DFrame(GameWorld& world, const std::size_t framesBackFromLatest) noexcept {
    return world3D.GetSimulationDomain().PlaybackFrameFromLatest(framesBackFromLatest, world);
}

}  // namespace Afire
