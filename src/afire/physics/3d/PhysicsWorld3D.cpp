#include "afire/physics/3d/PhysicsWorld3D.hpp"

#include "afire/core/Array.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/physics/3d/colliders/Collider3D.hpp"
#include "afire/physics/3d/colliders/DynamicBody3D.hpp"
#include "afire/physics/3d/colliders/ColliderBakePipeline3D.hpp"
#include "afire/physics/3d/simulation/ContactResolver3D.hpp"
#include "afire/physics/3d/simulation/JointSolver3D.hpp"
#include "afire/physics/3d/PhysicsBodyHandoff3D.hpp"
#include "afire/physics/3d/simulation/RigidbodyIntegrator3D.hpp"
#include "afire/physics/3d/SpatialHashGrid3D.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <algorithm>

namespace Afire {
namespace {

void SortDynamicBodiesByEntityId(Array<DynamicBody3D>& bodies) {
    if (bodies.GetSize() < 2) {
        return;
    }
    std::stable_sort(
            bodies.GetData(),
            bodies.GetData() + bodies.GetSize(),
            [](const DynamicBody3D& a, const DynamicBody3D& b) noexcept {
                const EntityId idA = a.obj != nullptr ? a.obj->GetId() : kInvalidEntityId;
                const EntityId idB = b.obj != nullptr ? b.obj->GetId() : kInvalidEntityId;
                return idA < idB;
            });
}

void SortCollidersByOwnerEntityId(Array<Collider3D>& colliders) {
    if (colliders.GetSize() < 2) {
        return;
    }
    std::stable_sort(
            colliders.GetData(),
            colliders.GetData() + colliders.GetSize(),
            [](const Collider3D& a, const Collider3D& b) noexcept {
                const GameObject* ownerA = a.GetOwner();
                const GameObject* ownerB = b.GetOwner();
                const EntityId idA = ownerA != nullptr ? ownerA->GetId() : kInvalidEntityId;
                const EntityId idB = ownerB != nullptr ? ownerB->GetId() : kInvalidEntityId;
                return idA < idB;
            });
}

}  // namespace

void PhysicsWorld3D::ResetFixedStepAccumulator() noexcept {
    fixedStepClock.ResetAccumulator();
}

void PhysicsWorld3D::EnableFixedStep(const float fixedDtSeconds, const int maxStepsPerFrame) noexcept {
    settings.fixedSimulationTimestep = (fixedDtSeconds > 0.0F) ? fixedDtSeconds : 0.0F;
    settings.maxFixedSimulationStepsPerFrame = maxStepsPerFrame > 0 ? maxStepsPerFrame : 1;
    fixedStepClock.SetFixedTimestepSeconds(settings.fixedSimulationTimestep);
    fixedStepClock.SetMaxStepsPerFrame(settings.maxFixedSimulationStepsPerFrame);
    fixedStepClock.ResetAccumulator();
}

void PhysicsWorld3D::DisableFixedStep() noexcept {
    settings.fixedSimulationTimestep = 0.0F;
    fixedStepClock.SetFixedTimestepSeconds(0.0F);
    fixedStepClock.ResetAccumulator();
}

void PhysicsWorld3D::Step(GameWorld& world, const float fixedDt) {
    if (fixedDt <= 0.0F) {
        return;
    }

    PhysicsBodyHandoff3D::SynchronizeAttachedBodies(world);
    if (!simulationDomain.ShouldAdvanceLiveSimulation()) {
        return;
    }

    const int substeps = std::max(1, settings.substeps);
    const float h = fixedDt / static_cast<float>(substeps);

    Array<Collider3D> colliders;
    SpatialHashGrid3D broadPhase;
    ColliderBakePipeline3D::GetDefault().Rebuild(world, broadPhaseCellSize, colliders, broadPhase);
    if (settings.stableSimulationOrdering) {
        SortCollidersByOwnerEntityId(colliders);
        // Rebuild spatial hash after reorder so cell lists match collider indices.
        broadPhase.Clear();
        broadPhase.SetCellSize(broadPhaseCellSize);
        for (std::size_t i = 0; i < colliders.GetSize(); ++i) {
            if (colliders[i].IsValid()) {
                broadPhase.InsertIndexedAabb(static_cast<std::uint32_t>(i), colliders[i].GetBounds());
            }
        }
    }

    Array<std::uint32_t> queryScratch;
    Array<DynamicBody3D> bodies;
    CollectDynamicBodies3D(world, bodies);
    if (settings.stableSimulationOrdering) {
        SortDynamicBodiesByEntityId(bodies);
    }

    for (int s = 0; s < substeps; ++s) {
        contactBroadcaster.BeginSubstep();
        RigidbodyIntegrator3D::IntegrateSubstep(world, bodies, h, settings, colliders, broadPhase, queryScratch);
        ContactResolver3D::ApplyStaticNormalImpulses(
                bodies, colliders, broadPhase, queryScratch, h, settings, &contactBroadcaster);
        ContactResolver3D::ResolvePenetrations(bodies, colliders, broadPhase, queryScratch, settings);
        ContactResolver3D::ResolveDynamicPairVelocities(bodies, h, settings, &contactBroadcaster);
        JointSolver3D::SolveSubstep(world, h, settings);
        contactBroadcaster.Flush(world);
    }

    simulationDomain.OnLiveStepFinished(world);
}

void PhysicsWorld3D::Simulate(GameWorld& world, const FrameTiming& timing) {
    const float frameDt = timing.deltaTimeSeconds;
    if (frameDt <= 0.0F) {
        return;
    }

    fixedStepClock.SetFixedTimestepSeconds(settings.fixedSimulationTimestep);
    fixedStepClock.SetMaxStepsPerFrame(settings.maxFixedSimulationStepsPerFrame);

    const int steps = fixedStepClock.BeginFrame(frameDt);
    for (int i = 0; i < steps; ++i) {
        Step(world, fixedStepClock.GetStepDeltaSeconds());
    }
}

}  // namespace Afire
