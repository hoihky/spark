#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/math/AxisAlignedBox.hpp"
#include "spark/scene/assets/AssetLoadEvents.hpp"
#include "spark/scene/assets/CachedAssetKind.hpp"
#include "spark/scene/assets/streaming/WorldRegionId.hpp"

namespace Spark {

/**
 * One asset pinned while a region is loaded (OPEN_WORLD A1 / B3).
 * Paths are cache keys / file paths understood by <c>WorldAssets</c>.
 */
struct RegionAssetEntry {
    Utf8String path{};
    CachedAssetKind kind = CachedAssetKind::Gltf;
    AssetLoadPriority priority = AssetLoadPriority::Normal;
};

/**
 * Data-driven region descriptor: world bounds, asset manifest, and dependency / preload hints.
 * Coordinate space is the same world space as <c>GameObject</c> transforms.
 */
struct WorldRegionDescriptor {
    WorldRegionId id = kInvalidWorldRegionId;
    Utf8String name{};
    AxisAlignedBox bounds{};
    Array<RegionAssetEntry> assets{};
    /** Regions that must reach Ready before this region may become Ready. */
    Array<WorldRegionId> dependsOn{};
    /** Optional regions to begin loading when this region starts loading (horizon preload). */
    Array<WorldRegionId> preloadHints{};
    AssetLoadPriority defaultPriority = AssetLoadPriority::Normal;
};

}  // namespace Spark
