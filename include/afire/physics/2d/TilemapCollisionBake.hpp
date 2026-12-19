#pragma once

#include "afire/core/Array.hpp"
#include "afire/ecs/components/physics/2d/TilemapCollider2DComponent.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/physics/2d/colliders/Collider2D.hpp"
#include "afire/physics/2d/Collision2D.hpp"
#include "afire/physics/2d/SpatialHashGrid2D.hpp"
#include "afire/scene/tilemap/TileCell.hpp"
#include "afire/scene/tilemap/TileDefinition.hpp"

namespace Afire {

class GameObject;

/**
 * Bakes one map cell into <c>outColliders</c> using tile definition + per-cell transform.
 * @return false when the cell has no collision contribution.
 */
bool AppendTilemapCellCollider2D(
        GameObject& owner,
        const TilemapCollider2DComponent& collider,
        const Matrix4& worldMatrix,
        float tileWorldSize,
        std::uint32_t tileX,
        std::uint32_t tileY,
        const TileCell& cell,
        const TileDefinition& definition,
        Array<Collider2D>& outColliders,
        SpatialHashGrid2D& outGrid);

}  // namespace Afire
