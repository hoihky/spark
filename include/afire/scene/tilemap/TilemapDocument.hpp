#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/scene/tilemap/TileCell.hpp"
#include "afire/scene/tilemap/TilemapLayerSortMode.hpp"
#include "afire/scene/tilemap/TilemapObject.hpp"

#include <cstdint>

namespace Afire {

/** Custom properties on map, tile layer, or object marker (Tiled / LDtk-style). */
using TilemapPropertyList = Array<TilemapObjectProperty>;

/** Per-tile custom properties from Tiled TSX <c>&lt;tile id="N"&gt;</c> blocks (local id, not GID). */
struct TilemapDocumentPerTileProperties {
    std::uint32_t localTileId = 0U;
    TilemapPropertyList properties{};
};

/** Resolved tileset used by a document (single-atlas maps; multiple entries for GID lookup). */
struct TilemapDocumentTileset {
    Utf8String name{};
    Utf8String imagePath{};
    std::uint32_t firstGid = 1U;
    std::uint32_t tileWidth = 16U;
    std::uint32_t tileHeight = 16U;
    std::uint32_t spacing = 0U;
    std::uint32_t margin = 0U;
    std::uint32_t columns = 1U;
    std::uint32_t tileCount = 0U;
    /** Pixel size of the tileset image (from Tiled <image width/height>). */
    std::uint32_t imageWidth = 0U;
    std::uint32_t imageHeight = 0U;
    TilemapPropertyList properties{};
    /** Optional per-local-tile properties from TSX <c>&lt;tile id="N"&gt;</c> blocks. */
    Array<TilemapDocumentPerTileProperties> perTileProperties{};
};

struct TilemapDocumentTileLayer {
    Utf8String name{};
    bool visible = true;
    std::int32_t orderInLayerOffset = 0;
    bool contributeCollision = true;
    bool contributeGameplayGrid = true;
    TilemapLayerSortMode sortMode = TilemapLayerSortMode::GridOrder;
    Array<TileCell> cells{};
    TilemapPropertyList properties{};
};

/**
 * Portable tilemap description (import/export). Independent of ECS; applied via
 * <c>TilemapDocumentApplier</c> or saved as <c>.afiremap</c>.
 */
struct TilemapDocument {
    static constexpr const char* kMagic = "afire_tilemap_v1";

    Utf8String sourceTmxPath{};
    std::uint32_t mapWidth = 0U;
    std::uint32_t mapHeight = 0U;
    /** World units per map tile (often <c>tilePixelSize / pixelsPerUnit</c>). */
    float tileWorldSize = 1.0F;
    std::int32_t sortOrderBase = 0;
    TilemapPropertyList mapProperties{};
    Array<TilemapDocumentTileset> tilesets{};
    Array<TilemapDocumentTileLayer> tileLayers{};
    Array<TilemapObjectLayer> objectLayers{};
};

}  // namespace Afire
