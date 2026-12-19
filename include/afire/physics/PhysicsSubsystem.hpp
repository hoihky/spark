#pragma once

#include "afire/physics/2d/CharacterController2D.hpp"
#include "afire/physics/2d/PhysicsQueries2D.hpp"
#include "afire/physics/2d/PhysicsWorld2D.hpp"
#include "afire/physics/2d/TriggerVolume2D.hpp"
#include "afire/physics/3d/CharacterController3D.hpp"
#include "afire/physics/3d/PhysicsQueries3D.hpp"
#include "afire/physics/3d/PhysicsWorld3D.hpp"
#include "afire/physics/3d/TriggerVolume3D.hpp"
#include "afire/physics/3d/simulation/PhysicsSimulationRecorder3D.hpp"
#include "afire/engine/FrameTiming.hpp"

namespace Afire {

class GameWorld;

/**
 * Facade over the Afire physics sub-system. Owns 2D/3D simulation worlds, query services, character controllers,
 * and trigger volumes so game code can configure once and step with a single object.
 *
 * Example:
 * @code
 * PhysicsSubsystem physics;
 * physics.GetWorld2D().GetSettings().gravityY = -30.0F;
 * physics.Simulate2D(world, timing);
 * physics.GetQueries2D().RebuildStatics(world);
 * physics.GetQueries2D().OverlapCircleStatics(px, py, 1.5F, filter, hits);
 * @endcode
 */
class PhysicsSubsystem {
public:
    /** Keeps query broad-phase cell size aligned with <c>PhysicsWorld2D</c>. */
    void SetBroadPhaseCellSize2D(float cellWorldSize) noexcept;

    void Simulate2D(GameWorld& world, const FrameTiming& timing);
    void SimulateCharacterControllers2D(GameWorld& world, const FrameTiming& timing);
    void SimulateTriggerVolumes2D(GameWorld& world, const FrameTiming& timing);
    void Simulate3D(GameWorld& world, const FrameTiming& timing);
    void SimulateCharacterControllers3D(GameWorld& world, const FrameTiming& timing);
    void SimulateTriggerVolumes3D(GameWorld& world, const FrameTiming& timing);

    /** Runs 3D rigidbody simulation, character controllers, and trigger volumes in the recommended order. */
    void SimulateAll3D(GameWorld& world, const FrameTiming& timing);

    /**
     * Single fixed 3D rigidbody step (no frame accumulator). Decouples sim from render <c>deltaTime</c>.
     * See <c>PhysicsWorld3D::Step</c> / OPEN_WORLD A4b.
     */
    void Step3D(GameWorld& world, float fixedDt);

    /**
     * One fixed tick: rigidbodies → character controllers → triggers, each advanced with <c>fixedDt</c>.
     * Preferred when the game owns a fixed simulation clock.
     */
    void StepAll3D(GameWorld& world, float fixedDt);

    [[nodiscard]] PhysicsWorld2D& GetWorld2D() noexcept { return world2D; }
    [[nodiscard]] const PhysicsWorld2D& GetWorld2D() const noexcept { return world2D; }

    [[nodiscard]] PhysicsWorld3D& GetWorld3D() noexcept { return world3D; }
    [[nodiscard]] const PhysicsWorld3D& GetWorld3D() const noexcept { return world3D; }

    [[nodiscard]] PhysicsQueryWorld2D& GetQueries2D() noexcept { return queries2D; }
    [[nodiscard]] const PhysicsQueryWorld2D& GetQueries2D() const noexcept { return queries2D; }

    [[nodiscard]] PhysicsQueryWorld3D& GetQueries3D() noexcept { return queries3D; }
    [[nodiscard]] const PhysicsQueryWorld3D& GetQueries3D() const noexcept { return queries3D; }

    [[nodiscard]] PhysicsSimulationDomain3D& GetSimulationDomain3D() noexcept {
        return world3D.GetSimulationDomain();
    }
    [[nodiscard]] const PhysicsSimulationDomain3D& GetSimulationDomain3D() const noexcept {
        return world3D.GetSimulationDomain();
    }

    /** Restores a recorded physics frame without advancing the solver (replay scrub). */
    bool PlaybackPhysics3DFrame(GameWorld& world, std::size_t framesBackFromLatest) noexcept;

    [[nodiscard]] CharacterControllerWorld2D& GetCharacterController2D() noexcept { return characterController2D; }
    [[nodiscard]] const CharacterControllerWorld2D& GetCharacterController2D() const noexcept {
        return characterController2D;
    }

    [[nodiscard]] TriggerVolumeWorld2D& GetTriggerVolumes2D() noexcept { return triggerVolumes2D; }
    [[nodiscard]] const TriggerVolumeWorld2D& GetTriggerVolumes2D() const noexcept { return triggerVolumes2D; }

    [[nodiscard]] CharacterControllerWorld3D& GetCharacterController3D() noexcept { return characterController3D; }
    [[nodiscard]] const CharacterControllerWorld3D& GetCharacterController3D() const noexcept {
        return characterController3D;
    }

    [[nodiscard]] TriggerVolumeWorld3D& GetTriggerVolumes3D() noexcept { return triggerVolumes3D; }
    [[nodiscard]] const TriggerVolumeWorld3D& GetTriggerVolumes3D() const noexcept { return triggerVolumes3D; }

private:
    PhysicsWorld2D world2D{};
    CharacterControllerWorld2D characterController2D{};
    TriggerVolumeWorld2D triggerVolumes2D{};
    PhysicsWorld3D world3D{};
    PhysicsQueryWorld2D queries2D{};
    PhysicsQueryWorld3D queries3D{};
    CharacterControllerWorld3D characterController3D{};
    TriggerVolumeWorld3D triggerVolumes3D{};
};

}  // namespace Afire
