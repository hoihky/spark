#pragma once

#include "spark/math/Frustum.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/foliage/GrassChunkCoordinate.hpp"
#include "spark/scene/foliage/GrassTerrainSurfaceProbe.hpp"

namespace Spark {

/** FOLIAGE F5-01 — conservative world AABB vs view frustum before chunk scatter/merge. */
class GrassChunkFrustumCull final {
public:
    /**
     * Builds a vertical AABB from terrain samples at chunk corners (fallback band when probe misses).
     * @returns false if the chunk is entirely outside <c>frustum</c>.
     */
    [[nodiscard]] static bool IntersectsChunk(
            const GrassChunkCoordinate& coord,
            float chunkSizeMeters,
            const Frustum& frustum,
            const GrassTerrainSurfaceProbe& terrainProbe,
            float bladeHeightMeters,
            const Vector3& verticalFallbackCenterWorld) noexcept;
};

}  // namespace Spark