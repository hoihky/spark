#include <gtest/gtest.h>

#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapAutotileComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapGameplayGridComponent.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/tilemap/TileAutotile.hpp"
#include "afire/scene/tilemap/TileDefinition.hpp"
#include "afire/scene/tilemap/TilemapBrush.hpp"
#include "afire/scene/tilemap/TilemapDerivedDataRebake.hpp"
#include "afire/scene/tilemap/TilemapEditRevision.hpp"
#include "afire/scene/tilemap/TilemapEditSession.hpp"
#include "afire/scene/tilemap/TilemapGameplayWalkRule.hpp"

namespace {

Afire::SharedPtr<Afire::Tileset> MakeWalkableTileset(Afire::GameWorld& world) {
    Afire::Texture2D placeholder{};
    placeholder.GetName() = Afire::Utf8String("tests/derived_rebake_atlas");
    const Afire::SharedPtr<Afire::Texture2D> atlas = world.Assets().RegisterTexture(
            Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(placeholder)), "tests/derived_rebake_atlas");
    Afire::SharedPtr<Afire::Tileset> tileset = Afire::MakeShared<Afire::Tileset>(atlas, 4U, 4U);
    tileset->EnsureDefinitions();
    tileset->Definition(1U).flags = Afire::TileDefinitionFlags::None;
    tileset->Definition(2U).flags = Afire::TileDefinitionFlags::BlocksPathfinding;
    return tileset;
}

Afire::SharedPtr<Afire::Tileset> MakeAutotileTileset(Afire::GameWorld& world) {
    Afire::SharedPtr<Afire::Tileset> tileset = MakeWalkableTileset(world);
    tileset->Definition(10U).autotileGroup = 1U;
    Afire::TileAutotileRuleSet& rules = tileset->GetOrCreateAutotileRuleSet(1U);
    rules.variants[0U].tileId = 20U;
    rules.variants[2U].tileId = 21U;
    return tileset;
}

}  // namespace

TEST(TilemapDerivedDataRebake, RegionFromRevisionExpandsMargin) {
    Afire::TilemapEditRevision revision{};
    revision.kind = Afire::TilemapEditChangeKind::CellPaint;
    revision.dirtyRegion = Afire::TilemapCellRegion::SingleCell(0U, 2U, 2U);

    const Afire::TilemapCellRegion expanded = Afire::TilemapCellRegion::FromRevision(revision, 8U, 8U, 1U);
    EXPECT_EQ(expanded.minX, 1U);
    EXPECT_EQ(expanded.maxX, 3U);
    EXPECT_EQ(expanded.minY, 1U);
    EXPECT_EQ(expanded.maxY, 3U);
}

TEST(TilemapDerivedDataRebake, PartialGameplayGridRebake) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeWalkableTileset(world), 4U, 4U, 1.0F, 0);
    for (std::uint32_t y = 0; y < 4U; ++y) {
        for (std::uint32_t x = 0; x < 4U; ++x) {
            tilemap->SetTile(0U, x, y, 1U);
        }
    }
    auto* grid = map->AddComponent<Afire::TilemapGameplayGridComponent>();
    grid->SetWalkRule(Afire::TilemapGameplayWalkRule::OccupiedWalkable);
    grid->RebakeIfNeeded(*map);
    EXPECT_TRUE(grid->GetWalkability().IsWalkable(0, 0));

    tilemap->SetTile(0U, 3U, 3U, 2U);
    const Afire::TilemapCellRegion region = Afire::TilemapCellRegion::SingleCell(0U, 3U, 3U);
    grid->RebakeRegion(*map, region);
    EXPECT_FALSE(grid->GetWalkability().IsWalkable(3, 3));
    EXPECT_TRUE(grid->GetWalkability().IsWalkable(0, 0));
}

TEST(TilemapDerivedDataRebake, EditSessionWiresRevisionToRebake) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeWalkableTileset(world), 3U, 3U, 1.0F, 0);
    tilemap->SetTile(0U, 0U, 0U, 1U);
    map->AddComponent<Afire::TilemapGameplayGridComponent>()->SetWalkRule(Afire::TilemapGameplayWalkRule::OccupiedWalkable);

    Afire::TilemapEditSession session{};
    ASSERT_TRUE(session.Attach(*map));
    Afire::TilemapBrush brush{};
    brush.mode = Afire::TilemapBrush::Mode::Single;
    brush.single = Afire::TileCell::FromTileId(2U);
    session.SetBrush(brush);
    EXPECT_TRUE(session.PaintCell(1U, 1U));

    Afire::TilemapDerivedDataRebaker::Options options{};
    options.autotile = false;
    const Afire::TilemapDerivedDataRebaker::Result result = session.RebakeDerivedDataForLastEdit(*map, options);
    EXPECT_TRUE(result.DidRebakeGameplayGrid());
    const Afire::TilemapGameplayGridComponent* grid = map->GetComponent<Afire::TilemapGameplayGridComponent>();
    ASSERT_NE(grid, nullptr);
    EXPECT_FALSE(grid->GetWalkability().IsWalkable(1, 1));
}

TEST(TilemapDerivedDataRebake, PartialAutotileRebakeUpdatesNeighbor) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeAutotileTileset(world), 3U, 3U, 1.0F, 0);
    tilemap->SetPaintTile(0U, 1U, 1U, 10U);
    map->AddComponent<Afire::TilemapAutotileComponent>();

    Afire::TilemapEditRevision revision{};
    revision.kind = Afire::TilemapEditChangeKind::CellPaint;
    revision.dirtyRegion = Afire::TilemapCellRegion::SingleCell(0U, 1U, 1U);

    Afire::TilemapDerivedDataRebaker rebaker{};
    Afire::TilemapDerivedDataRebaker::Options options{};
    options.gameplayGrid = false;
    const Afire::TilemapDerivedDataRebaker::Result result = rebaker.RebakeForRevision(*map, revision, options);
    EXPECT_TRUE(result.DidRebakeAutotile());
    EXPECT_EQ(tilemap->GetTileCell(0U, 1U, 1U).tileId, 20U);

    tilemap->SetPaintTile(0U, 2U, 1U, 10U);
    revision.dirtyRegion = Afire::TilemapCellRegion::SingleCell(0U, 2U, 1U);
    static_cast<void>(rebaker.RebakeForRevision(*map, revision, options));
    EXPECT_EQ(tilemap->GetTileCell(0U, 1U, 1U).tileId, 21U);
}
