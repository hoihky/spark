#pragma once

#include "spark/engine/FrameTiming.hpp"
#include "spark/physics/3d/simulation/PhysicsContactBroadcaster3D.hpp"
#include "spark/physics/3d/simulation/PhysicsFixedStepClock.hpp"
#include "spark/physics/3d/simulation/PhysicsSimulationRecorder3D.hpp"

namespace Spark {

class GameWorld;

/** Vertical gravity (+Y up); typical -24. */
struct PhysicsWorld3DSettings {
    float gravityY = -24.0F;
    float maxFallSpeed = 80.0F;
    int resolveIterations = 8;
    /** Fixed substeps per frame for stability (≥1). Each substep uses <c>deltaTime / substeps</c>. */
    int substeps = 1;
    /** Soft position iterations for <c>DistanceJoint3DComponent</c> constraints per substep. */
    int jointIterations = 0;
    /**
     * Baumgarte-style normal separation velocity added after contact impulses on the first position iteration
     * (reduces residual penetration from repeated projections). Set to 0 to disable.
     */
    float baumgarteContactBias = 0.14F;
    float baumgarteMaxSeparationVelocity = 8.0F;
    float contactPenetrationSlop = 0.0015F;
    /**
     * Binary-search steps along the proposed translation vs statics (0 = disabled).
     * Uses a conservative inflated-AABB query along the motion segment to reduce tunneling.
     */
    int sweptStaticCcdBinaryIterations = 10;
    /**
     * Binary-search steps along translation vs other dynamic colliders (0 = disabled).
     * Uses relative-motion swept CCD (OPEN_WORLD E5) against other rigidbodies and, when enabled,
     * character controllers — complements static swept CCD for fast small bodies.
     */
    int sweptDynamicCcdBinaryIterations = 8;
    /**
     * When true, dynamic–dynamic CCD also treats <c>CharacterController3DComponent</c> entities as
     * kinematic obstacles (planned delta from controller velocity / move input).
     */
    bool ccdAgainstCharacterControllers = true;
    /**
     * When &gt; 0, <c>Simulate</c> advances in fixed steps of this many seconds (accumulator).
     * When 0, each frame uses <c>FrameTiming::deltaTimeSeconds</c> directly (variable / non-fixed mode).
     * Prefer <c>Step(fixedDt)</c> when the game owns its own fixed clock.
     */
    float fixedSimulationTimestep = 0.0F;
    /** Caps fixed steps per frame when <c>fixedSimulationTimestep</c> is enabled (spiral-of-death guard). */
    int maxFixedSimulationStepsPerFrame = 8;
    /**
     * When true, dynamic bodies and baked colliders are sorted by <c>EntityId</c> each step
     * so contact resolution order is stable for QA / replay (OPEN_WORLD A4).
     */
    bool stableSimulationOrdering = true;
    /**
     * Kinetic Coulomb friction applies only for contacts with meaningful normal approach (m/s). Static contacts use
     * pre-restitution <c>v·n</c> (negative into the surface); sphere–sphere uses positive closing speed along <c>n</c>.
     * Stops repeated position iterations from treating resting/sliding overlap as impacts (avoids tangential "glue").
     */
    float frictionImpactNormalSpeed = 0.48F;
};

/**
 * 3D physics simulation world. Integrates dynamic sphere/capsule rigidbodies against static box/capsule geometry,
 * with optional swept CCD, Baumgarte contact bias, and joint constraints.
 */
class PhysicsWorld3D {
public:
    static constexpr float DefaultBroadPhaseCellSize = 2.0F;

    PhysicsWorld3D() = default;
    explicit PhysicsWorld3D(PhysicsWorld3DSettings settingsIn) noexcept : settings(settingsIn) {}

    /**
     * Frame entry: accumulates render <c>deltaTime</c> and runs zero or more <c>Step</c> calls.
     * When <c>fixedSimulationTimestep &gt; 0</c>, each step uses that fixed dt (decoupled from render).
     * When 0, runs a single variable step equal to the frame delta.
     */
    void Simulate(GameWorld& world, const FrameTiming& timing);

    /**
     * Exactly one physics step with the given dt (OPEN_WORLD A4b).
     * Does not touch the frame accumulator — use when the game drives fixed ticks itself.
     */
    void Step(GameWorld& world, float fixedDt);

    [[nodiscard]] PhysicsWorld3DSettings& GetSettings() noexcept { return settings; }
    [[nodiscard]] const PhysicsWorld3DSettings& GetSettings() const noexcept { return settings; }
    void SetSettings(PhysicsWorld3DSettings settingsIn) noexcept { settings = settingsIn; }

    void SetBroadPhaseCellSize(float cellWorldSize) noexcept { broadPhaseCellSize = cellWorldSize; }
    [[nodiscard]] float GetBroadPhaseCellSize() const noexcept { return broadPhaseCellSize; }

    /** Enables accumulator-based fixed stepping for subsequent <c>Simulate</c> calls. */
    void EnableFixedStep(float fixedDtSeconds, int maxStepsPerFrame = 8) noexcept;
    /** Disables fixed stepping (<c>Simulate</c> uses variable frame delta). */
    void DisableFixedStep() noexcept;
    [[nodiscard]] bool IsFixedStepEnabled() const noexcept { return settings.fixedSimulationTimestep > 0.0F; }

    void ResetFixedStepAccumulator() noexcept;
    [[nodiscard]] const PhysicsFixedStepClock& GetFixedStepClock() const noexcept { return fixedStepClock; }

    [[nodiscard]] PhysicsSimulationDomain3D& GetSimulationDomain() noexcept { return simulationDomain; }
    [[nodiscard]] const PhysicsSimulationDomain3D& GetSimulationDomain() const noexcept { return simulationDomain; }

    [[nodiscard]] PhysicsContactBroadcaster3D& GetContactBroadcaster() noexcept { return contactBroadcaster; }
    [[nodiscard]] const PhysicsContactBroadcaster3D& GetContactBroadcaster() const noexcept {
        return contactBroadcaster;
    }

private:
    PhysicsWorld3DSettings settings{};
    float broadPhaseCellSize = DefaultBroadPhaseCellSize;
    PhysicsFixedStepClock fixedStepClock{};
    PhysicsSimulationDomain3D simulationDomain{};
    PhysicsContactBroadcaster3D contactBroadcaster{};
};

}  // namespace Spark
