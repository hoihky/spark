#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapMapSourceComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapObjectLayerComponent.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/tilemap/TilemapDocumentCapture.hpp"
#include "afire/scene/tilemap/TilemapDocumentSerializer.hpp"
#include "afire/scene/tilemap/TilemapEditRevision.hpp"
#include "afire/scene/tilemap/TilemapLayerSortMode.hpp"
#include "afire/scene/tilemap/TilemapPick.hpp"

namespace {

Afire::SharedPtr<Afire::Tileset> MakeTestTileset(Afire::GameWorld& world) {
    Afire::Texture2D placeholder{};
    placeholder.GetName() = Afire::Utf8String("tests/tilemap_capture_atlas");
    const Afire::SharedPtr<Afire::Texture2D> atlas = world.Assets().RegisterTexture(
            Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(placeholder)), "tests/tilemap_capture_atlas");
    return Afire::MakeShared<Afire::Tileset>(atlas, 4U, 4U);
}

}  // namespace

TEST(TilemapCapturePick, CaptureRoundTripsLayersAndSortMode) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    map->AddComponent<Afire::TransformComponent>()->SetTranslation({2.0F, 3.0F, 0.0F});
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeTestTileset(world), 4U, 3U, 1.0F, 5);
    static_cast<void>(tilemap->AddLayer("Foreground"));
    tilemap->GetLayer(1U).sortMode = Afire::TilemapLayerSortMode::WorldY;
    tilemap->SetTile(0U, 1U, 1U, 2U);
    tilemap->SetTile(1U, 1U, 1U, 7U);

    auto* source = map->AddComponent<Afire::TilemapMapSourceComponent>();
    source->SetAfireMapPath("maps/demo.afiremap");

    const Afire::TilemapDocumentCapturer capturer{};
    const Afire::TilemapDocumentCapturer::Result captured = capturer.CaptureFromOwner(*map);
    ASSERT_TRUE(captured.IsSuccess());
    EXPECT_EQ(captured.GetDocument().mapWidth, 4U);
    EXPECT_EQ(captured.GetDocument().mapHeight, 3U);
    EXPECT_EQ(captured.GetDocument().sortOrderBase, 5);
    EXPECT_EQ(captured.GetDocument().sourceTmxPath, Afire::Utf8String("maps/demo.afiremap"));
    EXPECT_EQ(captured.GetDocument().tileLayers.GetSize(), 2U);
    EXPECT_EQ(captured.GetDocument().tileLayers[1U].sortMode, Afire::TilemapLayerSortMode::WorldY);
    EXPECT_EQ(captured.GetDocument().tileLayers[0U].cells[1U + 1U * 4U].tileId, 2U);
    EXPECT_EQ(captured.GetDocument().tileLayers[1U].cells[1U + 1U * 4U].tileId, 7U);
    EXPECT_FALSE(captured.GetDocument().tilesets.IsEmpty());
    EXPECT_EQ(captured.GetDocument().tilesets[0U].imagePath, Afire::Utf8String("tests/tilemap_capture_atlas"));
}

TEST(TilemapCapturePick, PickTopmostAndObjectMarker) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeTestTileset(world), 4U, 4U, 1.0F, 0);
    static_cast<void>(tilemap->AddLayer("Top"));
    tilemap->SetTile(0U, 2U, 2U, 1U);
    tilemap->SetTile(1U, 2U, 2U, 9U);

    auto* objects = map->AddComponent<Afire::TilemapObjectLayerComponent>();
    static_cast<void>(objects->AddObjectLayer("Spawns"));
    Afire::TilemapObjectMarker marker{};
    marker.cellX = 2;
    marker.cellY = 2;
    marker.offsetX = 0.5F;
    marker.offsetY = 0.5F;
    const std::uint32_t markerId = objects->AddMarker(0U, marker);

    const Afire::TilemapPicker picker{};
    const Afire::TilemapCellPick top = picker.PickTopmostTile(*map, *tilemap, {2.5F, 2.5F});
    EXPECT_TRUE(top.IsHit());
    EXPECT_EQ(top.GetLayerIndex(), 1U);
    EXPECT_EQ(top.GetTile().tileId, 9U);

    const Afire::TilemapCellPick layer0 = picker.PickCellOnLayer(*map, *tilemap, 0U, {2.5F, 2.5F});
    EXPECT_TRUE(layer0.IsHit());
    EXPECT_EQ(layer0.GetTile().tileId, 1U);

    const Afire::TilemapObjectPick obj = picker.PickNearestObjectMarker(*map, *tilemap, *objects, {2.5F, 2.5F}, 0.6F);
    EXPECT_TRUE(obj.IsHit());
    EXPECT_EQ(obj.GetMarkerId(), markerId);
}

TEST(TilemapCapturePick, RevisionTrackerMergesDirtyRegion) {
    Afire::TilemapRevisionTracker tracker{};
    const Afire::TilemapEditRevision a = tracker.RecordCellChange(0U, 1U, 2U);
    EXPECT_EQ(a.revision, 1U);
    EXPECT_EQ(a.dirtyRegion.minX, 1U);
    EXPECT_EQ(a.dirtyRegion.maxY, 2U);

    const Afire::TilemapEditRevision b = tracker.RecordCellChange(0U, 3U, 4U);
    EXPECT_EQ(b.revision, 2U);
    EXPECT_EQ(b.dirtyRegion.minX, 1U);
    EXPECT_EQ(b.dirtyRegion.maxX, 3U);
    EXPECT_EQ(b.dirtyRegion.maxY, 4U);
}

TEST(TilemapCapturePick, SerializerRoundTripsSortMode) {
    Afire::TilemapDocument document{};
    document.mapWidth = 2U;
    document.mapHeight = 2U;
    Afire::TilemapDocumentTileLayer layer{};
    layer.name = Afire::Utf8String("L0");
    layer.sortMode = Afire::TilemapLayerSortMode::WorldY;
    layer.cells.Resize(4U);
    document.tileLayers.PushBack(layer);

    Afire::Utf8String text{};
    Afire::TilemapDocumentSerializer serializer{};
    ASSERT_TRUE(serializer.WriteToString(document, text));

    Afire::TilemapDocument parsed{};
    ASSERT_TRUE(serializer.ReadFromString(text.CStr(), parsed));
    EXPECT_EQ(parsed.tileLayers.GetSize(), 1U);
    EXPECT_EQ(parsed.tileLayers[0U].sortMode, Afire::TilemapLayerSortMode::WorldY);
}
