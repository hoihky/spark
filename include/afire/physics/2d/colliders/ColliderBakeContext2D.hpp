#pragma once

#include "afire/core/Array.hpp"
#include "afire/physics/2d/colliders/Collider2D.hpp"
#include "afire/physics/2d/SpatialHashGrid2D.hpp"

namespace Afire {

/** Output targets passed to each <c>IColliderBakeStrategy2D</c> during a broad-phase rebuild. */
struct ColliderBakeContext2D {
    Array<Collider2D>& colliders;
    SpatialHashGrid2D& grid;
};

}  // namespace Afire
