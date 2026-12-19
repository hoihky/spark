#include <gtest/gtest.h>

#include "afire/core/SimulationRng.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "afire/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "afire/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/physics/3d/CollisionFilter3D.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/physics/3d/PhysicsWorld3D.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace {

Afire::GameObject* AddStaticFloor(Afire::GameWorld& world) {
    Afire::GameObject* floor = world.Entities().Create();
    floor->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, -0.5F, 0.0F});
    auto* box = floor->AddComponent<Afire::BoxCollider3DComponent>(Afire::Vector3{10.0F, 0.5F, 10.0F});
    box->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));
    box->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());
    return floor;
}

Afire::GameObject* AddDynamicSphere(Afire::GameWorld& world, const Afire::Vector3& position) {
    Afire::GameObject* object = world.Entities().Create();
    object->AddComponent<Afire::TransformComponent>()->SetTranslation(position);
    auto* sphere = object->AddComponent<Afire::SphereCollider3DComponent>(0.25F);
    sphere->SetCategoryBits(Afire::CollisionFilter3D::DefaultCategory());
    sphere->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());
    object->AddComponent<Afire::Rigidbody3DComponent>();
    return object;
}

}  // namespace

TEST(SimulationRngTest, SameSeedProducesSameSequence) {
    Afire::SimulationRng a{0xC0FFEEULL};
    Afire::SimulationRng b{0xC0FFEEULL};
    for (int i = 0; i < 32; ++i) {
        EXPECT_EQ(a.NextU32(), b.NextU32());
        EXPECT_FLOAT_EQ(a.NextFloat01(), b.NextFloat01());
    }
}

TEST(SimulationRngTest, ForkIsIndependentOfParent) {
    Afire::SimulationRng parent{12345ULL};
    const Afire::SimulationRng childA = parent.Fork(1);
    const Afire::SimulationRng childB = parent.Fork(1);
    Afire::SimulationRng a = childA;
    Afire::SimulationRng b = childB;
    EXPECT_EQ(a.NextU64(), b.NextU64());

    Afire::SimulationRng different = parent.Fork(2);
    EXPECT_NE(childA.GetState(), different.GetState());
}

TEST(SimulationRngTest, NextBoundedRespectsRange) {
    Afire::SimulationRng rng{99ULL};
    for (int i = 0; i < 100; ++i) {
        EXPECT_LT(rng.NextBounded(7u), 7u);
    }
    EXPECT_EQ(rng.NextBounded(0u), 0u);
}

TEST(PhysicsWorld3DStepTest, StepUsesProvidedFixedDtNotFrameAccumulator) {
    Afire::GameWorld world{};
    AddStaticFloor(world);
    Afire::GameObject* ball = AddDynamicSphere(world, Afire::Vector3{0.0F, 2.0F, 0.0F});

    Afire::PhysicsWorld3D physics{};
    physics.DisableFixedStep();
    physics.ResetFixedStepAccumulator();

    constexpr float kFixedDt = 1.0F / 60.0F;
    const float yBefore = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.y;
    physics.Step(world, kFixedDt);
    const float yAfter = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.y;
    EXPECT_LT(yAfter, yBefore);
    EXPECT_FLOAT_EQ(physics.GetFixedStepClock().GetAccumulatorSeconds(), 0.0F);
}

TEST(PhysicsWorld3DStepTest, EnableFixedStepMakesSimulateUseFixedDt) {
    Afire::PhysicsWorld3D physics{};
    physics.EnableFixedStep(1.0F / 60.0F, 4);
    EXPECT_TRUE(physics.IsFixedStepEnabled());
    EXPECT_FLOAT_EQ(physics.GetSettings().fixedSimulationTimestep, 1.0F / 60.0F);

    Afire::GameWorld world{};
    AddStaticFloor(world);
    AddDynamicSphere(world, Afire::Vector3{0.0F, 3.0F, 0.0F});

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.05F;
    physics.Simulate(world, timing);
    EXPECT_GE(physics.GetFixedStepClock().GetAccumulatorSeconds(), 0.0F);
}

TEST(PhysicsSubsystemStepTest, StepAll3DAdvancesWithFixedDt) {
    Afire::GameWorld world{};
    AddStaticFloor(world);
    Afire::GameObject* ball = AddDynamicSphere(world, Afire::Vector3{0.0F, 2.5F, 0.0F});

    Afire::PhysicsSubsystem physics{};
    physics.GetWorld3D().EnableFixedStep(1.0F / 60.0F);

    const float yBefore = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.y;
    world.Physics(physics).StepAll3D(1.0F / 60.0F);
    const float yAfter = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.y;
    EXPECT_LT(yAfter, yBefore);
}

TEST(GameWorldSimulationRngTest, FacetExposesSameRngInstance) {
    Afire::GameWorld world{};
    world.GetSimulationRng().Seed(42ULL);
    EXPECT_EQ(&world.Simulation().Rng(), &world.GetSimulationRng());
    const std::uint32_t first = world.Simulation().Rng().NextU32();
    world.GetSimulationRng().Seed(42ULL);
    EXPECT_EQ(world.Simulation().Rng().NextU32(), first);
}
