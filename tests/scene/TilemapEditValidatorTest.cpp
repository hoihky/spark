#include <gtest/gtest.h>

#include "afire/scene/tilemap/TilemapEditValidator.hpp"

namespace {

Afire::TilemapDocument MakeMinimalDocument(const std::uint32_t width, const std::uint32_t height) {
    Afire::TilemapDocument document{};
    document.mapWidth = width;
    document.mapHeight = height;
    Afire::TilemapDocumentTileset tileset{};
    tileset.tileCount = 4U;
    tileset.columns = 2U;
    tileset.imagePath = Afire::Utf8String("afire/missing_atlas_for_test.png");
    document.tilesets.PushBack(tileset);
    Afire::TilemapDocumentTileLayer layer{};
    layer.name = Afire::Utf8String("Ground");
    layer.cells.Reserve(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (std::uint32_t y = 0; y < height; ++y) {
        for (std::uint32_t x = 0; x < width; ++x) {
            layer.cells.PushBack(Afire::TileCell::FromTileId(1U));
        }
    }
    document.tileLayers.PushBack(layer);
    return document;
}

}  // namespace

TEST(TilemapEditValidator, CleanDocumentPasses) {
    const Afire::TilemapDocument document = MakeMinimalDocument(2U, 2U);
    Afire::TilemapEditValidator validator{};
    Afire::TilemapEditValidator::Options options{};
    options.checkAtlasFiles = false;
    const Afire::TilemapEditValidationReport report = validator.Validate(document, options);
    EXPECT_TRUE(report.IsClean());
}

TEST(TilemapEditValidator, OrphanTileIdDetected) {
    Afire::TilemapDocument document = MakeMinimalDocument(2U, 2U);
    document.tileLayers[0].cells[0] = Afire::TileCell::FromTileId(99U);
    Afire::TilemapEditValidator validator{};
    Afire::TilemapEditValidator::Options options{};
    options.checkAtlasFiles = false;
    const Afire::TilemapEditValidationReport report = validator.Validate(document, options);
    EXPECT_FALSE(report.IsClean());
    EXPECT_EQ(report.GetIssues()[0].GetKind(), Afire::TilemapEditIssueKind::OrphanTileId);
}

TEST(TilemapEditValidator, LayerCellCountMismatch) {
    Afire::TilemapDocument document = MakeMinimalDocument(2U, 2U);
    document.tileLayers[0].cells.PopBack();
    Afire::TilemapEditValidator validator{};
    Afire::TilemapEditValidator::Options options{};
    options.checkAtlasFiles = false;
    const Afire::TilemapEditValidationReport report = validator.Validate(document, options);
    EXPECT_FALSE(report.IsClean());
    EXPECT_EQ(report.GetIssues()[0].GetKind(), Afire::TilemapEditIssueKind::LayerCellCountMismatch);
}

TEST(TilemapEditValidator, ObjectMarkerOffMap) {
    Afire::TilemapDocument document = MakeMinimalDocument(2U, 2U);
    Afire::TilemapObjectLayer objectLayer{};
    objectLayer.name = Afire::Utf8String("Objects");
    Afire::TilemapObjectMarker marker{};
    marker.cellX = 5;
    marker.cellY = 0;
    objectLayer.markers.PushBack(marker);
    document.objectLayers.PushBack(objectLayer);
    Afire::TilemapEditValidator validator{};
    Afire::TilemapEditValidator::Options options{};
    options.checkAtlasFiles = false;
    const Afire::TilemapEditValidationReport report = validator.Validate(document, options);
    EXPECT_FALSE(report.IsClean());
    EXPECT_EQ(report.GetIssues()[0].GetKind(), Afire::TilemapEditIssueKind::ObjectMarkerOffMap);
}
