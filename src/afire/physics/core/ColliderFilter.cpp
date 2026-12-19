#include "afire/physics/core/ColliderFilter.hpp"

#include "afire/physics/2d/Collision2D.hpp"
#include "afire/physics/3d/Collision3D.hpp"
#include "afire/physics/2d/PhysicsQueries2D.hpp"

namespace Afire {

ColliderFilter ColliderFilter::FromStaticCollider2D(const StaticCollider2D& collider) noexcept {
    ColliderFilter filter{};
    filter.categoryBits = collider.categoryBits;
    filter.maskBits = collider.maskBits;
    filter.isTrigger = collider.isTrigger;
    return filter;
}

ColliderFilter ColliderFilter::FromStaticCollider3D(const StaticCollider3DSim& collider) noexcept {
    ColliderFilter filter{};
    filter.categoryBits = CollisionFilter2D::DefaultCategory();
    filter.maskBits = CollisionFilter2D::AllLayersMask();
    filter.isTrigger = false;
    (void)collider;
    return filter;
}

ColliderFilter ColliderFilter::FromPhysicsQueryFilter2D(const PhysicsQueryFilter2D& query) noexcept {
    ColliderFilter filter{};
    filter.categoryBits = query.queryCategoryBits;
    filter.maskBits = query.queryMaskBits;
    filter.isTrigger = false;
    return filter;
}

}  // namespace Afire
