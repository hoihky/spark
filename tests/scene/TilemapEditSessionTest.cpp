
#include <gtest/gtest.h>

#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/tilemap/TilemapBrush.hpp"
#include "afire/scene/tilemap/TilemapEditSession.hpp"

namespace {

Afire::SharedPtr<Afire::Tileset> MakeTestTileset(Afire::GameWorld& world) {
    Afire::Texture2D placeholder{};
    placeholder.GetName() = Afire::Utf8String("tests/tilemap_edit_atlas");
    const Afire::SharedPtr<Afire::Texture2D> atlas = world.Assets().RegisterTexture(
            Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(placeholder)), "tests/tilemap_edit_atlas");
    return Afire::MakeShared<Afire::Tileset>(atlas, 4U, 4U);
}

}  // namespace

TEST(TilemapEditSession, PaintUndoRedoAndRevision) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeTestTileset(world), 4U, 4U, 1.0F, 0);

    Afire::TilemapEditSession session{};
    ASSERT_TRUE(session.Attach(*map));

    Afire::TilemapBrush brush{};
    brush.mode = Afire::TilemapBrush::Mode::Single;
    brush.single = Afire::TileCell::FromTileId(3U);
    session.SetBrush(brush);

    EXPECT_TRUE(session.PaintCell(1U, 1U));
    EXPECT_EQ(tilemap->GetTileCell(0U, 1U, 1U).tileId, 3U);
    EXPECT_EQ(session.GetRevisionTracker().GetCurrentRevision(), 1U);
    EXPECT_FALSE(session.CanRedo());

    EXPECT_TRUE(session.Undo());
    EXPECT_TRUE(tilemap->GetTileCell(0U, 1U, 1U).IsEmpty());
    EXPECT_TRUE(session.CanRedo());

    EXPECT_TRUE(session.Redo());
    EXPECT_EQ(tilemap->GetTileCell(0U, 1U, 1U).tileId, 3U);
}

TEST(TilemapEditSession, GestureCoalescesStroke) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeTestTileset(world), 6U, 1U, 1.0F, 0);

    Afire::TilemapEditSession session{};
    ASSERT_TRUE(session.Attach(*map));

    Afire::TilemapBrush brush{};
    brush.mode = Afire::TilemapBrush::Mode::Single;
    brush.single = Afire::TileCell::FromTileId(2U);
    session.SetBrush(brush);

    session.BeginGesture();
    EXPECT_TRUE(session.PaintCell(0U, 0U));
    EXPECT_TRUE(session.PaintCell(1U, 0U));
    EXPECT_TRUE(session.PaintCell(2U, 0U));
    session.EndGesture();

    EXPECT_EQ(session.GetRevisionTracker().GetCurrentRevision(), 1U);
    EXPECT_TRUE(session.Undo());
    EXPECT_TRUE(tilemap->GetTileCell(0U, 0U, 0U).IsEmpty());
    EXPECT_TRUE(tilemap->GetTileCell(0U, 2U, 0U).IsEmpty());
}

TEST(TilemapEditSession, LineRectFillAndResize) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeTestTileset(world), 5U, 5U, 1.0F, 0);

    Afire::TilemapEditSession session{};
    ASSERT_TRUE(session.Attach(*map));

    Afire::TilemapBrush brush{};
    brush.mode = Afire::TilemapBrush::Mode::Single;
    brush.single = Afire::TileCell::FromTileId(4U);
    session.SetBrush(brush);

    EXPECT_TRUE(session.PaintLine(0U, 0U, 4U, 0U));
    EXPECT_EQ(tilemap->GetTileCell(0U, 2U, 0U).tileId, 4U);

    EXPECT_TRUE(session.PaintRect(1U, 1U, 3U, 3U, true));
    EXPECT_EQ(tilemap->GetTileCell(0U, 2U, 2U).tileId, 4U);

    tilemap->SetTileCell(0U, 0U, 4U, Afire::TileCell::FromTileId(1U));
    tilemap->SetTileCell(0U, 1U, 4U, Afire::TileCell::FromTileId(1U));
    session.GetDocumentMutable().tileLayers[0U].cells[0U + 4U * 5U] = Afire::TileCell::FromTileId(1U);
    session.GetDocumentMutable().tileLayers[0U].cells[1U + 4U * 5U] = Afire::TileCell::FromTileId(1U);
    EXPECT_TRUE(session.FloodFill(0U, 4U));
    EXPECT_EQ(tilemap->GetTileCell(0U, 1U, 4U).tileId, 4U);

    EXPECT_TRUE(session.ResizeMap(6U, 6U));
    EXPECT_EQ(tilemap->GetMapWidth(), 6U);
    EXPECT_EQ(tilemap->GetTileCell(0U, 2U, 0U).tileId, 4U);
    EXPECT_TRUE(session.Undo());
    EXPECT_EQ(tilemap->GetMapWidth(), 5U);
}

TEST(TilemapEditSession, TerrainAndRandomBrushes) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    map->AddComponent<Afire::TilemapComponent>(MakeTestTileset(world), 2U, 2U, 1.0F, 0);

    Afire::TilemapEditSession session{};
    ASSERT_TRUE(session.Attach(*map));

    Afire::TilemapBrush terrain{};
    terrain.mode = Afire::TilemapBrush::Mode::TerrainPaint;
    terrain.terrainPaintId = 5U;
    session.SetBrush(terrain);
    EXPECT_TRUE(session.PaintCell(0U, 0U));
    EXPECT_EQ(session.GetDocument().tileLayers[0U].cells[0U].paintTileId, 5U);

    Afire::TilemapBrush random{};
    random.mode = Afire::TilemapBrush::Mode::RandomPalette;
    random.paletteTileIds.PushBack(7U);
    random.paletteTileIds.PushBack(8U);
    random.randomSeed = 42U;
    session.SetBrush(random);
    EXPECT_TRUE(session.PaintCell(1U, 1U));
    const std::uint16_t id = session.GetDocument().tileLayers[0U].cells[1U + 1U * 2U].tileId;
    EXPECT_TRUE(id == 7U || id == 8U);
}
