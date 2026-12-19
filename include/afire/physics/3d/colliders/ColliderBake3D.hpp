#pragma once

#include "afire/core/Array.hpp"
#include "afire/physics/3d/colliders/Collider3D.hpp"
#include "afire/physics/3d/SpatialHashGrid3D.hpp"

namespace Afire {

inline void PushCollider3D(
        Array<Collider3D>& colliders,
        SpatialHashGrid3D& grid,
        Collider3D&& collider) {
    const std::uint32_t idx = static_cast<std::uint32_t>(colliders.GetSize());
    const CollisionAabb3 bounds = collider.GetBounds();
    colliders.PushBack(MoveTemp(collider));
    grid.InsertIndexedAabb(idx, bounds);
}

}  // namespace Afire
