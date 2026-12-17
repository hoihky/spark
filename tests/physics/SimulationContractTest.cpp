#include <gtest/gtest.h>

#include "spark/core/SimulationRng.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "spark/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "spark/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "spark/engine/FrameTiming.hpp"
#include "spark/physics/3d/CollisionFilter3D.hpp"
#include "spark/physics/PhysicsSubsystem.hpp"
#include "spark/physics/3d/PhysicsWorld3D.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace {

Spark::GameObject* AddStaticFloor(Spark::GameWorld& world) {
    Spark::GameObject* floor = world.Entities().Create();
    floor->AddComponent<Spark::TransformComponent>()->SetTranslation(Spark::Vector3{0.0F, -0.5F, 0.0F});
    auto* box = floor->AddComponent<Spark::BoxCollider3DComponent>(Spark::Vector3{10.0F, 0.5F, 10.0F});
    box->SetCategoryBits(Spark::CollisionFilter3D::LayerBit(Spark::PhysicsLayers3D::Environment));
    box->SetMaskBits(Spark::CollisionFilter3D::AllLayersMask());
    return floor;
}

Spark::GameObject* AddDynamicSphere(Spark::GameWorld& world, const Spark::Vector3& position) {
    Spark::GameObject* object = world.Entities().Create();
    object->AddComponent<Spark::TransformComponent>()->SetTranslation(position);
    auto* sphere = object->AddComponent<Spark::SphereCollider3DComponent>(0.25F);
    sphere->SetCategoryBits(Spark::CollisionFilter3D::DefaultCategory());
    sphere->SetMaskBits(Spark::CollisionFilter3D::AllLayersMask());
    object->AddComponent<Spark::Rigidbody3DComponent>();
    return object;
}

}  // namespace

TEST(SimulationRngTest, SameSeedProducesSameSequence) {
    Spark::SimulationRng a{0xC0FFEEULL};
    Spark::SimulationRng b{0xC0FFEEULL};
    for (int i = 0; i < 32; ++i) {
        EXPECT_EQ(a.NextU32(), b.NextU32());
        EXPECT_FLOAT_EQ(a.NextFloat01(), b.NextFloat01());
    }
}

TEST(SimulationRngTest, ForkIsIndependentOfParent) {
    Spark::SimulationRng parent{12345ULL};
    const Spark::SimulationRng childA = parent.Fork(1);
    const Spark::SimulationRng childB = parent.Fork(1);
    Spark::SimulationRng a = childA;
    Spark::SimulationRng b = childB;
    EXPECT_EQ(a.NextU64(), b.NextU64());

    Spark::SimulationRng different = parent.Fork(2);
    EXPECT_NE(childA.GetState(), different.GetState());
}

TEST(SimulationRngTest, NextBoundedRespectsRange) {
    Spark::SimulationRng rng{99ULL};
    for (int i = 0; i < 100; ++i) {
        EXPECT_LT(rng.NextBounded(7u), 7u);
    }
    EXPECT_EQ(rng.NextBounded(0u), 0u);
}

TEST(PhysicsWorld3DStepTest, StepUsesProvidedFixedDtNotFrameAccumulator) {
    Spark::GameWorld world{};
    AddStaticFloor(world);
    Spark::GameObject* ball = AddDynamicSphere(world, Spark::Vector3{0.0F, 2.0F, 0.0F});

    Spark::PhysicsWorld3D physics{};
    physics.DisableFixedStep();
    physics.ResetFixedStepAccumulator();

    constexpr float kFixedDt = 1.0F / 60.0F;
    const float yBefore = ball->GetComponent<Spark::TransformComponent>()->GetLocalTransform().translation.y;
    physics.Step(world, kFixedDt);
    const float yAfter = ball->GetComponent<Spark::TransformComponent>()->GetLocalTransform().translation.y;
    EXPECT_LT(yAfter, yBefore);
    EXPECT_FLOAT_EQ(physics.GetFixedStepClock().GetAccumulatorSeconds(), 0.0F);
}

TEST(PhysicsWorld3DStepTest, EnableFixedStepMakesSimulateUseFixedDt) {
    Spark::PhysicsWorld3D physics{};
    physics.EnableFixedStep(1.0F / 60.0F, 4);
    EXPECT_TRUE(physics.IsFixedStepEnabled());
    EXPECT_FLOAT_EQ(physics.GetSettings().fixedSimulationTimestep, 1.0F / 60.0F);

    Spark::GameWorld world{};
    AddStaticFloor(world);
    AddDynamicSphere(world, Spark::Vector3{0.0F, 3.0F, 0.0F});

    Spark::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.05F;
    physics.Simulate(world, timing);
    EXPECT_GE(physics.GetFixedStepClock().GetAccumulatorSeconds(), 0.0F);
}

TEST(PhysicsSubsystemStepTest, StepAll3DAdvancesWithFixedDt) {
    Spark::GameWorld world{};
    AddStaticFloor(world);
    Spark::GameObject* ball = AddDynamicSphere(world, Spark::Vector3{0.0F, 2.5F, 0.0F});

    Spark::PhysicsSubsystem physics{};
    physics.GetWorld3D().EnableFixedStep(1.0F / 60.0F);

    const float yBefore = ball->GetComponent<Spark::TransformComponent>()->GetLocalTransform().translation.y;
    world.Physics(physics).StepAll3D(1.0F / 60.0F);
    const float yAfter = ball->GetComponent<Spark::TransformComponent>()->GetLocalTransform().translation.y;
    EXPECT_LT(yAfter, yBefore);
}

TEST(GameWorldSimulationRngTest, FacetExposesSameRngInstance) {
    Spark::GameWorld world{};
    world.GetSimulationRng().Seed(42ULL);
    EXPECT_EQ(&world.Simulation().Rng(), &world.GetSimulationRng());
    const std::uint32_t first = world.Simulation().Rng().NextU32();
    world.GetSimulationRng().Seed(42ULL);
    EXPECT_EQ(world.Simulation().Rng().NextU32(), first);
}
