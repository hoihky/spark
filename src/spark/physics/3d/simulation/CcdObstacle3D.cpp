#include "spark/physics/3d/simulation/CcdObstacle3D.hpp"

namespace Spark {

CcdObstacle3D CcdObstacle3D::Make(
        GameObject* ownerIn,
        const DynamicCollider3D& colliderAtStart,
        const Vector3& plannedDeltaIn,
        const ColliderFilter& filterIn) noexcept {
    CcdObstacle3D obstacle{};
    obstacle.owner = ownerIn;
    obstacle.startSnapshot = colliderAtStart.ToLegacySnapshot();
    obstacle.plannedDelta = plannedDeltaIn;
    obstacle.filter = filterIn;
    return obstacle;
}

DynamicCollider3D CcdObstacle3D::ColliderAtFraction(const float t) const noexcept {
    DynamicCollider3D collider = DynamicCollider3D::FromLegacySnapshot(startSnapshot);
    if (t != 0.0F) {
        collider.Translate({plannedDelta.x * t, plannedDelta.y * t, plannedDelta.z * t});
    }
    return collider;
}

bool CcdObstacle3D::OverlapsMoverAtFraction(
        const DynamicCollider3D& moverAtStart,
        const Vector3& moverDelta,
        const float t) const noexcept {
    DynamicCollider3D mover = DynamicCollider3D::FromLegacySnapshot(moverAtStart.ToLegacySnapshot());
    if (t != 0.0F) {
        mover.Translate({moverDelta.x * t, moverDelta.y * t, moverDelta.z * t});
    }
    DynamicCollider3D obstacle = ColliderAtFraction(t);
    return mover.Overlaps(obstacle);
}

}  // namespace Spark
