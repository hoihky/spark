#pragma once

#include "afire/math/Frustum.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/foliage/GrassChunkCoordinate.hpp"
#include "afire/scene/foliage/GrassTerrainSurfaceProbe.hpp"

namespace Afire {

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

}  // namespace Afire