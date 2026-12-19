#include <gtest/gtest.h>

#include "afire/animation/character/KinematicCharacterMotor.hpp"
#include "afire/animation/character/MotionArbitrationMode.hpp"
#include "afire/animation/character/MotionArbitrator.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/scene/core/GameWorld.hpp"

TEST(MotionArbitratorTest, GameplayDrivenIgnoresRootMotion) {
    Afire::GameWorld world{};
    Afire::GameObject* body = world.CreateGameObject();
    auto* transform = body->AddComponent<Afire::TransformComponent>();
    auto* controller = body->AddComponent<Afire::CharacterController3DComponent>();
    ASSERT_NE(transform, nullptr);

    Afire::KinematicCharacterMotor motor{};
    motor.Bind(controller, transform);

    Afire::MotionArbitrator arbitrator{};
    arbitrator.SetMode(Afire::MotionArbitrationMode::GameplayDriven);
    arbitrator.BeginFrame();
    arbitrator.SetGameplayWishVelocity({3.0F, 0.0F, 0.0F});
    arbitrator.AccumulateRootMotionDelta({1.0F, 0.0F, 0.0F});
    arbitrator.ApplyGameplayToMotor(motor);
    EXPECT_FLOAT_EQ(controller->GetMoveInput().x, 3.0F);
    arbitrator.ApplyRootMotionToMotor(motor);
    EXPECT_FLOAT_EQ(transform->GetLocalTransform().translation.x, 0.0F);
}

TEST(MotionArbitratorTest, RootMotionExclusiveAppliesDelta) {
    Afire::GameWorld world{};
    Afire::GameObject* body = world.CreateGameObject();
    auto* transform = body->AddComponent<Afire::TransformComponent>();
    auto* controller = body->AddComponent<Afire::CharacterController3DComponent>();
    ASSERT_NE(transform, nullptr);

    Afire::KinematicCharacterMotor motor{};
    motor.Bind(controller, transform);

    Afire::MotionArbitrator arbitrator{};
    arbitrator.SetMode(Afire::MotionArbitrationMode::RootMotionExclusive);
    arbitrator.BeginFrame();
    arbitrator.SetGameplayWishVelocity({3.0F, 0.0F, 0.0F});
    arbitrator.AccumulateRootMotionDelta({0.0F, 0.0F, 2.0F});
    arbitrator.ApplyGameplayToMotor(motor);
    EXPECT_FLOAT_EQ(controller->GetMoveInput().x, 0.0F);
    arbitrator.ApplyRootMotionToMotor(motor);
    EXPECT_FLOAT_EQ(transform->GetLocalTransform().translation.z, 2.0F);
}
