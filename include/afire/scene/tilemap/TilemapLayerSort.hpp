#pragma once

#include "afire/core/Array.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/tilemap/TilemapLayerSortMode.hpp"

#include <cstdint>

namespace Afire {

/** Stable-sorts tile instances for draw order within one layer batch. */
class TilemapLayerSorter final {
public:
    void StableSortInstances(
            Array<SceneTilemapTileInstance>& tiles,
            std::uint32_t begin,
            std::uint32_t count,
            TilemapLayerSortMode mode,
            const Matrix4& worldTransform,
            float tileWorldSize) const noexcept;
};

}  // namespace Afire
