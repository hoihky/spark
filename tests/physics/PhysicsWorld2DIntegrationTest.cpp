#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/2d/BoxCollider2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/physics/2d/PhysicsWorld2D.hpp"
#include "afire/scene/core/GameWorld.hpp"

TEST(PhysicsWorld2DIntegration, DynamicBoxRestsOnStaticPlatform) {
    Afire::GameWorld world{};

    Afire::GameObject* platform = world.CreateGameObject();
    Afire::TransformComponent* platformTr = platform->AddComponent<Afire::TransformComponent>();
    platformTr->SetTranslation({21.0F, -1.625F, 0.0F});
    platformTr->SetScale({66.0F, 3.25F, 1.0F});
    platform->AddComponent<Afire::BoxCollider2DComponent>();

    Afire::GameObject* player = world.CreateGameObject();
    Afire::TransformComponent* playerTr = player->AddComponent<Afire::TransformComponent>();
    playerTr->SetTranslation({-8.5F, 0.54F, 0.0F});
    playerTr->SetScale({0.8F, 1.08F, 1.0F});
    player->AddComponent<Afire::BoxCollider2DComponent>();
    Afire::Rigidbody2DComponent* playerRb =
            player->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Dynamic, 1.0F);

    Afire::PhysicsWorld2D physics{};
    physics.GetSettings().gravityY = -32.0F;
    physics.GetSettings().maxFallSpeed = 46.0F;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;

    for (int step = 0; step < 180; ++step) {
        physics.Simulate(world, timing);
    }

    const float playerY = playerTr->GetLocalTransform().translation.y;
    EXPECT_GT(playerY, -2.0F) << "player fell through the platform";
    EXPECT_LT(playerY, 2.0F) << "player was launched upward unexpectedly";
    EXPECT_NEAR(playerRb->GetVelocity().y, 0.0F, 0.5F);
    EXPECT_TRUE(playerRb->IsGrounded());
}

TEST(PhysicsWorld2DIntegration, DynamicBoxWithNegativeScaleRestsOnStaticPlatform) {
    Afire::GameWorld world{};

    Afire::GameObject* platform = world.CreateGameObject();
    Afire::TransformComponent* platformTr = platform->AddComponent<Afire::TransformComponent>();
    platformTr->SetTranslation({21.0F, -1.625F, 0.0F});
    platformTr->SetScale({66.0F, 3.25F, 1.0F});
    platform->AddComponent<Afire::BoxCollider2DComponent>();

    Afire::GameObject* player = world.CreateGameObject();
    Afire::TransformComponent* playerTr = player->AddComponent<Afire::TransformComponent>();
    playerTr->SetTranslation({-8.5F, 0.54F, 0.0F});
    playerTr->SetScale({-0.8F, 1.08F, 1.0F});
    player->AddComponent<Afire::BoxCollider2DComponent>();
    Afire::Rigidbody2DComponent* playerRb =
            player->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Dynamic, 1.0F);

    Afire::PhysicsWorld2D physics{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;

    for (int step = 0; step < 180; ++step) {
        physics.Simulate(world, timing);
    }

    EXPECT_GT(playerTr->GetLocalTransform().translation.y, -2.0F);
    EXPECT_TRUE(playerRb->IsGrounded());
}

TEST(PhysicsWorld2DIntegration, LargeDeltaTimeDoesNotTunnelThroughFloor) {
    Afire::GameWorld world{};

    Afire::GameObject* platform = world.CreateGameObject();
    Afire::TransformComponent* platformTr = platform->AddComponent<Afire::TransformComponent>();
    platformTr->SetTranslation({21.0F, -1.625F, 0.0F});
    platformTr->SetScale({66.0F, 3.25F, 1.0F});
    platform->AddComponent<Afire::BoxCollider2DComponent>();

    Afire::GameObject* player = world.CreateGameObject();
    Afire::TransformComponent* playerTr = player->AddComponent<Afire::TransformComponent>();
    playerTr->SetTranslation({-8.5F, 0.54F, 0.0F});
    playerTr->SetScale({0.8F, 1.08F, 1.0F});
    player->AddComponent<Afire::BoxCollider2DComponent>();
    Afire::Rigidbody2DComponent* playerRb =
            player->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Dynamic, 1.0F);

    Afire::PhysicsWorld2D physics{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.25F;

    physics.Simulate(world, timing);

    EXPECT_GT(playerTr->GetLocalTransform().translation.y, -2.0F);
    EXPECT_TRUE(playerRb->IsGrounded());
}
