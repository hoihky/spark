#pragma once

#include "afire/core/Array.hpp"
#include "afire/scene/foliage/GrassChunkCoordinate.hpp"

namespace Afire {

/** Orders chunk coordinates so the camera-neighborhood fills the instance budget nearest-first. */
class GrassFieldChunkDistanceSort {
public:
    static void SortByViewDistance(
            Array<GrassChunkCoordinate>& coords,
            float viewWorldX,
            float viewWorldZ,
            float chunkSizeMeters) noexcept;
};

}  // namespace Afire
