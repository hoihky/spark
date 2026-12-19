#include <gtest/gtest.h>

#include "afire/ai/NavigationSubsystem.hpp"
#include "afire/ecs/components/ai/GridNavAgent2DComponent.hpp"
#include "afire/ecs/components/ai/GridNavTarget2DComponent.hpp"
#include "afire/ecs/components/ai/GridPathFollower2DComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapGameplayGridComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/tilemap/TilemapGameplayWalkRule.hpp"

namespace {

Afire::SharedPtr<Afire::Tileset> MakeTestTileset(Afire::GameWorld& world) {
    Afire::Texture2D placeholder{};
    placeholder.GetName() = Afire::Utf8String("tests/grid_nav_atlas");
    const Afire::SharedPtr<Afire::Texture2D> atlas =
            world.Assets().RegisterTexture(Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(placeholder)), "tests/grid_nav_atlas");
    return Afire::MakeShared<Afire::Tileset>(atlas, 8U, 8U);
}

}  // namespace

TEST(GridNav2DComponents, AgentFindsPathAcrossOpenGrid) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeTestTileset(world), 6U, 6U, 1.0F, 0);
    for (std::uint32_t y = 0; y < 6U; ++y) {
        for (std::uint32_t x = 0; x < 6U; ++x) {
            tilemap->SetTile(0U, x, y, 1U);
        }
    }
    tilemap->SetTile(0U, 2U, 2U, 0U);
    auto* grid = map->AddComponent<Afire::TilemapGameplayGridComponent>();
    grid->SetWalkRule(Afire::TilemapGameplayWalkRule::OccupiedWalkable);
    grid->RebakeIfNeeded(*map);

    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>()->SetTranslation({0.5F, 0.5F, 0.0F});
    auto* nav = player->AddComponent<Afire::GridNavAgent2DComponent>();
    nav->SetGridSourceObject(map);
    nav->SetGoalMode(Afire::GridNavGoalMode2D::GridCell);
    Afire::GridPathfinder::Cell goal{};
    goal.x = 5;
    goal.y = 5;
    nav->SetGoalCell(goal);
    nav->SetRepathEveryFrame(true);

    Afire::ProcessGridNavAgents2D(world, 0.016F);
    EXPECT_TRUE(nav->HasPath());
    EXPECT_GT(nav->GetWorldWaypoints().GetSize(), 1U);
}

TEST(GridNav2DComponents, PathFollowerLinksToAgent) {
    Afire::GameWorld world{};
    Afire::GameObject* owner = world.CreateGameObject();
    auto* nav = owner->AddComponent<Afire::GridNavAgent2DComponent>();
    auto* follower = owner->AddComponent<Afire::GridPathFollower2DComponent>();
    follower->SetNavAgent(nav);
    follower->SetMaxSpeed(9.0F);
    EXPECT_EQ(follower->GetNavAgent(), nav);
    EXPECT_FLOAT_EQ(follower->GetMaxSpeed(), 9.0F);
    EXPECT_EQ(follower->UpdatePriority(), 125);
}

TEST(GridNav2DComponents, TargetObjectResolvesGoalCell) {
    Afire::GameWorld world{};
    Afire::GameObject* map = world.CreateGameObject();
    Afire::TilemapComponent* tilemap = map->AddComponent<Afire::TilemapComponent>(MakeTestTileset(world), 4U, 4U, 1.0F, 0);
    tilemap->SetTile(0U, 1U, 1U, 1U);
    auto* grid = map->AddComponent<Afire::TilemapGameplayGridComponent>();
    grid->SetWalkRule(Afire::TilemapGameplayWalkRule::OccupiedWalkable);
    grid->RebakeIfNeeded(*map);

    Afire::GameObject* target = world.CreateGameObject();
    target->AddComponent<Afire::TransformComponent>()->SetTranslation({2.5F, 2.5F, 0.0F});
    target->AddComponent<Afire::GridNavTarget2DComponent>();

    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>()->SetTranslation({0.5F, 0.5F, 0.0F});
    auto* nav = player->AddComponent<Afire::GridNavAgent2DComponent>();
    nav->SetGridSourceObject(map);
    nav->SetGoalMode(Afire::GridNavGoalMode2D::TargetObject);
    nav->SetGoalTarget(target);

    Afire::ProcessGridNavAgents2D(world, 0.016F);
    EXPECT_TRUE(nav->HasPath());
}
