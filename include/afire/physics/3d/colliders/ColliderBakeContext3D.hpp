#pragma once

#include "afire/core/Array.hpp"
#include "afire/physics/3d/colliders/Collider3D.hpp"
#include "afire/physics/3d/SpatialHashGrid3D.hpp"

namespace Afire {

/** Output targets passed to each <c>IColliderBakeStrategy3D</c> during a broad-phase rebuild. */
struct ColliderBakeContext3D {
    Array<Collider3D>& colliders;
    SpatialHashGrid3D& grid;
};

}  // namespace Afire
