#include "afire/scene/tilemap/TileGameplayProperties.hpp"
#include "afire/scene/tilemap/TileDefinition.hpp"
#include "afire/scene/tilemap/Tileset.hpp"

#include <gtest/gtest.h>

TEST(TileGameplayPropertiesTest, WalkableSetsForceWalkableAndNoCollision) {
    Afire::TileDefinition def{};
    Afire::TilemapPropertyList props{};
    Afire::TilemapObjectProperty walk{};
    walk.key = Afire::Utf8String("afire_walkable");
    walk.value = Afire::Utf8String("true");
    props.PushBack(walk);

    Afire::ApplyTileGameplayPropertiesToDefinition(def, props);
    EXPECT_EQ(def.collisionShape, Afire::TileCollisionShape::None);
    EXPECT_TRUE(def.HasFlag(Afire::TileDefinitionFlags::ForceWalkable));
}

TEST(TileGameplayPropertiesTest, CollisionPropertyMapsShapes) {
    Afire::TileDefinition def{};
    Afire::TilemapPropertyList props{};
    Afire::TilemapObjectProperty col{};
    col.key = Afire::Utf8String("afire_collision");
    col.value = Afire::Utf8String("bottom_half");
    props.PushBack(col);

    Afire::ApplyTileGameplayPropertiesToDefinition(def, props);
    EXPECT_EQ(def.collisionShape, Afire::TileCollisionShape::BottomHalf);
}
