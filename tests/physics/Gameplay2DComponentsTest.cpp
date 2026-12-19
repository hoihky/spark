#include <gtest/gtest.h>

#include <algorithm>

#include "afire/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/gameplay/InteractableComponent.hpp"
#include "afire/ecs/components/gameplay/PickupComponent.hpp"
#include "afire/ecs/components/physics/2d/BoxCollider2DComponent.hpp"
#include "afire/ecs/components/physics/2d/CharacterController2DComponent.hpp"
#include "afire/ecs/components/physics/2d/OneWayPlatform2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/ecs/components/physics/2d/TriggerVolume2DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/scene/core/GameWorld.hpp"

TEST(Gameplay2DComponents, CharacterControllerJumpAndGround) {
    Afire::GameWorld world{};

    Afire::GameObject* platform = world.CreateGameObject();
    Afire::TransformComponent* platformTr = platform->AddComponent<Afire::TransformComponent>();
    platformTr->SetTranslation({0.0F, -1.0F, 0.0F});
    platformTr->SetScale({10.0F, 2.0F, 1.0F});
    platform->AddComponent<Afire::BoxCollider2DComponent>();

    Afire::GameObject* player = world.CreateGameObject();
    Afire::TransformComponent* playerTr = player->AddComponent<Afire::TransformComponent>();
    playerTr->SetTranslation({0.0F, 0.5F, 0.0F});
    player->AddComponent<Afire::BoxCollider2DComponent>();
    Afire::Rigidbody2DComponent* playerRb =
            player->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Dynamic, 1.0F);
    auto* controller = player->AddComponent<Afire::CharacterController2DComponent>();
    controller->SetJumpSpeed(12.0F);

    Afire::PhysicsSubsystem physics{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;

    for (int i = 0; i < 90; ++i) {
        controller->SetMoveInputX(0.0F);
        physics.Simulate2D(world, timing);
    }
    EXPECT_TRUE(controller->IsGrounded());

    controller->RequestJump();
    physics.Simulate2D(world, timing);
    EXPECT_GT(playerRb->GetVelocity().y, 5.0F);
}

TEST(Gameplay2DComponents, TriggerVolumeEnterExitStay) {
    Afire::GameWorld world{};

    Afire::GameObject* zone = world.CreateGameObject();
    zone->AddComponent<Afire::TransformComponent>();
    auto* volume = zone->AddComponent<Afire::TriggerVolume2DComponent>(
            Afire::TriggerVolume2DShape::Box, Afire::Vector2{2.0F, 2.0F});
    int enterCount = 0;
    int stayCount = 0;
    int exitCount = 0;
    volume->SetOnEnter([&](Afire::GameObject&) { ++enterCount; });
    volume->SetOnStay([&](Afire::GameObject&) { ++stayCount; });
    volume->SetOnExit([&](Afire::GameObject&) { ++exitCount; });

    Afire::GameObject* probe = world.CreateGameObject();
    Afire::TransformComponent* probeTr = probe->AddComponent<Afire::TransformComponent>();
    probeTr->SetTranslation({0.0F, 0.0F, 0.0F});
    probe->AddComponent<Afire::BoxCollider2DComponent>();
    probe->AddComponent<Afire::Rigidbody2DComponent>();

    Afire::PhysicsSubsystem physics{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;

    physics.Simulate2D(world, timing);
    EXPECT_EQ(enterCount, 1);
    EXPECT_GE(stayCount, 0);

    physics.Simulate2D(world, timing);
    EXPECT_GE(stayCount, 1);

    probeTr->SetTranslation({10.0F, 0.0F, 0.0F});
    physics.Simulate2D(world, timing);
    EXPECT_EQ(exitCount, 1);
}

TEST(Gameplay2DComponents, PickupAutoCollectViaTriggerSignal) {
    Afire::GameWorld world{};

    Afire::GameObject* gem = world.CreateGameObject();
    gem->AddComponent<Afire::TransformComponent>();
    gem->AddComponent<Afire::TriggerVolume2DComponent>(Afire::TriggerVolume2DShape::Circle);
    auto* pickup = gem->AddComponent<Afire::PickupComponent>();
    pickup->SetItemId("gem");
    pickup->SetQuantity(1);
    int collected = 0;
    pickup->SetOnCollected([&](Afire::GameObject&, const char* id, int qty) {
        EXPECT_STREQ(id, "gem");
        EXPECT_EQ(qty, 1);
        ++collected;
    });

    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>();
    player->AddComponent<Afire::BoxCollider2DComponent>();
    player->AddComponent<Afire::Rigidbody2DComponent>();

    Afire::PhysicsSubsystem physics{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;
    physics.Simulate2D(world, timing);

    EXPECT_EQ(collected, 1);
}

TEST(Gameplay2DComponents, InteractableManualCollect) {
    Afire::GameWorld world{};

    Afire::GameObject* chest = world.CreateGameObject();
    chest->AddComponent<Afire::TransformComponent>();
    auto* interactable = chest->AddComponent<Afire::InteractableComponent>();
    interactable->SetInteractionRadius(2.0F);
    auto* pickup = chest->AddComponent<Afire::PickupComponent>();
    pickup->SetAutoCollectOnTriggerEnter(false);
    pickup->SetDestroyOwnerOnCollect(false);
    bool collected = false;
    pickup->SetOnCollected([&](Afire::GameObject&, const char*, int) { collected = true; });
    interactable->SetOnInteract([&](Afire::GameObject& instigator) {
        chest->GetComponent<Afire::PickupComponent>()->TryCollect(instigator);
    });

    Afire::GameObject* player = world.CreateGameObject();
    Afire::TransformComponent* playerTr = player->AddComponent<Afire::TransformComponent>();
    playerTr->SetTranslation({0.5F, 0.0F, 0.0F});

    world.Gameplay().InteractIfPressed2D(*player, true);
    EXPECT_TRUE(collected);
}

TEST(Gameplay2DComponents, OneWayPlatformAllowsJumpThroughFromBelow) {
    Afire::GameWorld world{};

    Afire::GameObject* floor = world.CreateGameObject();
    Afire::TransformComponent* floorTr = floor->AddComponent<Afire::TransformComponent>();
    floorTr->SetTranslation({0.0F, -1.0F, 0.0F});
    floorTr->SetScale({12.0F, 2.0F, 1.0F});
    floor->AddComponent<Afire::BoxCollider2DComponent>();

    Afire::GameObject* oneWay = world.CreateGameObject();
    Afire::TransformComponent* oneWayTr = oneWay->AddComponent<Afire::TransformComponent>();
    oneWayTr->SetTranslation({0.0F, 2.0F, 0.0F});
    oneWayTr->SetScale({6.0F, 0.4F, 1.0F});
    oneWay->AddComponent<Afire::BoxCollider2DComponent>();
    oneWay->AddComponent<Afire::OneWayPlatform2DComponent>();

    Afire::GameObject* player = world.CreateGameObject();
    Afire::TransformComponent* playerTr = player->AddComponent<Afire::TransformComponent>();
    playerTr->SetTranslation({0.0F, 0.5F, 0.0F});
    player->AddComponent<Afire::BoxCollider2DComponent>();
    player->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Dynamic, 1.0F);
    auto* controller = player->AddComponent<Afire::CharacterController2DComponent>();
    controller->SetJumpSpeed(14.0F);

    Afire::PhysicsSubsystem physics{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;

    for (int i = 0; i < 60; ++i) {
        controller->SetMoveInputX(0.0F);
        physics.Simulate2D(world, timing);
    }
    EXPECT_TRUE(controller->IsGrounded());

    controller->RequestJump();
    float peakY = playerTr->GetLocalTransform().translation.y;
    for (int i = 0; i < 25; ++i) {
        controller->SetMoveInputX(0.0F);
        physics.Simulate2D(world, timing);
        peakY = std::max(peakY, playerTr->GetLocalTransform().translation.y);
    }

    EXPECT_GT(peakY, 2.0F);
}
