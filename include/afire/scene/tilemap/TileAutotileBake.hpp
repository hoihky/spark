#pragma once

#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/scene/tilemap/TilemapEditRevision.hpp"

namespace Afire {

/** Recomputes autotile display tiles from painted terrain ids. */
class TilemapAutotileBaker final {
public:
    void RebuildLayer(TilemapComponent& tilemap, std::uint32_t layerIndex) const noexcept;

    void RebuildLayerRegion(
            TilemapComponent& tilemap,
            std::uint32_t layerIndex,
            const TilemapCellRegion& region) const noexcept;
};

}  // namespace Afire
