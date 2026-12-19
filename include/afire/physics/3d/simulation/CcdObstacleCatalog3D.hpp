#pragma once

#include "afire/core/Array.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/physics/3d/colliders/DynamicBody3D.hpp"
#include "afire/physics/3d/simulation/CcdObstacle3D.hpp"
#include "afire/physics/core/ColliderFilter.hpp"

namespace Afire {

class GameWorld;

/**
 * Builds the set of moving solids that dynamic rigidbodies may CCD against for one substep
 * (other rigidbodies with planned deltas, optional character controllers).
 */
class CcdObstacleCatalog3D {
public:
    void Clear() noexcept { obstacles.Clear(); }

    void AddObstacle(CcdObstacle3D&& obstacle) noexcept { obstacles.PushBack(MoveTemp(obstacle)); }

    /**
     * Snapshot every dynamic body at its current collider pose with the given planned translation.
     * Trigger-shaped filters are skipped (overlap-only; they do not block CCD).
     */
    void RebuildFromDynamicBodies(
            const Array<DynamicBody3D>& bodies,
            const Array<Vector3>& plannedDeltas,
            const Array<ColliderFilter>& filters) noexcept;

    /**
     * Append character controllers as kinematic CCD obstacles.
     * Planned delta uses integrated <c>GetVelocity()</c> when non-zero, else horizontal move input.
     */
    void AppendCharacterControllers(GameWorld& world, float substepDt) noexcept;

    [[nodiscard]] const Array<CcdObstacle3D>& GetObstacles() const noexcept { return obstacles; }
    [[nodiscard]] Array<CcdObstacle3D>& GetObstacles() noexcept { return obstacles; }
    [[nodiscard]] std::size_t GetSize() const noexcept { return obstacles.GetSize(); }

private:
    Array<CcdObstacle3D> obstacles;
};

}  // namespace Afire
