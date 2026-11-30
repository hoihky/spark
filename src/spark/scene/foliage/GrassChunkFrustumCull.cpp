#include "spark/scene/foliage/GrassChunkFrustumCull.hpp"

#include <algorithm>

namespace Spark {

namespace {

constexpr float kFallbackVerticalHalfExtent = 48.0F;

void ExpandY(float y, float bladeHeight, float& outMinY, float& outMaxY) noexcept {
    outMinY = std::min(outMinY, y);
    outMaxY = std::max(outMaxY, y + bladeHeight);
}

}  // namespace

bool GrassChunkFrustumCull::IntersectsChunk(
        const GrassChunkCoordinate& coord,
        const float chunkSizeMeters,
        const Frustum& frustum,
        const GrassTerrainSurfaceProbe& terrainProbe,
        const float bladeHeightMeters,
        const Vector3& verticalFallbackCenterWorld) noexcept {
    const float minX = coord.WorldMinX(chunkSizeMeters);
    const float minZ = coord.WorldMinZ(chunkSizeMeters);
    const float maxX = minX + chunkSizeMeters;
    const float maxZ = minZ + chunkSizeMeters;

    const float corners[4][2] = {
            {minX, minZ},
            {maxX, minZ},
            {maxX, maxZ},
            {minX, maxZ},
    };

    float minY = verticalFallbackCenterWorld.y - kFallbackVerticalHalfExtent;
    float maxY = verticalFallbackCenterWorld.y + kFallbackVerticalHalfExtent;
    bool sampledTerrain = false;

    GrassTerrainSurfaceHit hit{};
    for (const float* corner : corners) {
        if (terrainProbe.ProbeWorld(corner[0], corner[1], hit) && hit.IsValid()) {
            sampledTerrain = true;
            ExpandY(hit.GetWorldHeight(), bladeHeightMeters, minY, maxY);
        }
    }

    if (sampledTerrain) {
        minY -= 0.15F;
        maxY += 0.15F;
    }

    const Vector3 boxMin{minX, minY, minZ};
    const Vector3 boxMax{maxX, maxY, maxZ};
    return frustum.IntersectsAxisAlignedBox(boxMin, boxMax);
}

}  // namespace Spark