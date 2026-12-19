#pragma once

#include "afire/ecs/GameObject.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/physics/3d/colliders/DynamicCollider3D.hpp"
#include "afire/physics/core/ColliderFilter.hpp"

namespace Afire {

/**
 * Start-of-substep snapshot of a moving solid used by dynamic–dynamic swept CCD.
 * Partner motion is applied as <c>plannedDelta * t</c> during the relative-time binary search.
 */
class CcdObstacle3D {
public:
    CcdObstacle3D() = default;
    CcdObstacle3D(CcdObstacle3D&&) noexcept = default;
    CcdObstacle3D& operator=(CcdObstacle3D&&) noexcept = default;
    CcdObstacle3D(const CcdObstacle3D&) = delete;
    CcdObstacle3D& operator=(const CcdObstacle3D&) = delete;

    [[nodiscard]] static CcdObstacle3D Make(
            GameObject* owner,
            const DynamicCollider3D& colliderAtStart,
            const Vector3& plannedDelta,
            const ColliderFilter& filter) noexcept;

    [[nodiscard]] GameObject* GetOwner() const noexcept { return owner; }
    [[nodiscard]] const ColliderFilter& GetFilter() const noexcept { return filter; }
    [[nodiscard]] const Vector3& GetPlannedDelta() const noexcept { return plannedDelta; }
    [[nodiscard]] const DynamicCollider3DSim& GetStartSnapshot() const noexcept { return startSnapshot; }

    /** Collider pose at normalized time <c>t</c> in [0,1] along this obstacle's planned motion. */
    [[nodiscard]] DynamicCollider3D ColliderAtFraction(float t) const noexcept;

    /**
     * True when the moving collider (start + <c>t * moverDelta</c>) overlaps this obstacle
     * (start + <c>t * plannedDelta</c>) at the same time fraction.
     */
    [[nodiscard]] bool OverlapsMoverAtFraction(
            const DynamicCollider3D& moverAtStart,
            const Vector3& moverDelta,
            float t) const noexcept;

private:
    GameObject* owner = nullptr;
    DynamicCollider3DSim startSnapshot{};
    Vector3 plannedDelta{Vector3::Zero};
    ColliderFilter filter{};
};

}  // namespace Afire
