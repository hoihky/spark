#pragma once

#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/scene/tilemap/TilemapEditRevision.hpp"
#include "afire/scene/tilemap/TilemapGameplayGrid.hpp"
#include "afire/scene/tilemap/TilemapGameplayWalkRule.hpp"

namespace Afire {

/** Builds <c>TilemapGameplayGrid</c> walkability from tilemap layers. */
class TilemapGameplayGridBaker final {
public:
    void BakeFull(
            const TilemapComponent& tilemap,
            TilemapGameplayWalkRule rule,
            TilemapGameplayGrid& outGrid) const;

    void BakeRegion(
            const TilemapComponent& tilemap,
            TilemapGameplayWalkRule rule,
            TilemapGameplayGrid& outGrid,
            const TilemapCellRegion& region) const;
};

}  // namespace Afire
