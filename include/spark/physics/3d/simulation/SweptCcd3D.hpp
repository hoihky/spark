#pragma once

#include "spark/core/Array.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/physics/3d/colliders/Collider3D.hpp"
#include "spark/physics/3d/colliders/DynamicCollider3D.hpp"
#include "spark/physics/3d/simulation/CcdObstacleCatalog3D.hpp"
#include "spark/physics/3d/SpatialHashGrid3D.hpp"
#include "spark/physics/core/ColliderFilter.hpp"

namespace Spark {

class GameObject;

/**
 * Swept translation CCD: binary-search the largest safe lambda along a motion segment
 * against static geometry and relative-motion dynamic obstacles (OPEN_WORLD E5).
 */
class SweptCcd3D {
public:
    [[nodiscard]] static bool AnyStaticOverlapForDynamic(
            const DynamicCollider3D& collider,
            const Array<Collider3D>& colliders,
            SpatialHashGrid3D& broadPhase,
            Array<std::uint32_t>& scratch) noexcept;

    [[nodiscard]] static float ComputeTranslationLambdaAgainstStatics(
            const DynamicCollider3D& colliderAtStart,
            const Vector3& track0,
            const Vector3& track1,
            int binaryIterations,
            const Array<Collider3D>& colliders,
            SpatialHashGrid3D& broadPhase,
            Array<std::uint32_t>& scratch) noexcept;

    /**
     * Relative-motion dynamic–dynamic CCD against a frozen obstacle catalog.
     * Self is skipped by owner pointer; layer masks use <c>ColliderFilter::ShouldCollideWith</c>.
     */
    [[nodiscard]] static bool AnyRelativeOverlapAgainstObstacles(
            const DynamicCollider3D& moverAtStart,
            const Vector3& moverDelta,
            float t,
            const CcdObstacleCatalog3D& catalog,
            const GameObject* selfOwner,
            const ColliderFilter& selfFilter) noexcept;

    [[nodiscard]] static float ComputeTranslationLambdaAgainstObstacles(
            const DynamicCollider3D& colliderAtStart,
            const Vector3& track0,
            const Vector3& track1,
            int binaryIterations,
            const CcdObstacleCatalog3D& catalog,
            const GameObject* selfOwner,
            const ColliderFilter& selfFilter) noexcept;
};

}  // namespace Spark
