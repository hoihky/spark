#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "afire/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/physics/3d/CollisionFilter3D.hpp"
#include "afire/physics/3d/PhysicsQueries3D.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/physics/3d/PhysicsWorld3D.hpp"
#include "afire/physics/3d/simulation/PhysicsFixedStepClock.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace {

Afire::GameObject* AddStaticFloor(Afire::GameWorld& world, const Afire::Vector3& center, const Afire::Vector3& halfExtents) {
    Afire::GameObject* floor = world.CreateGameObject();
    floor->AddComponent<Afire::TransformComponent>()->SetTranslation(center);
    auto* box = floor->AddComponent<Afire::BoxCollider3DComponent>(halfExtents);
    box->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));
    box->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());
    return floor;
}

Afire::GameObject* AddDynamicSphere(
        Afire::GameWorld& world,
        const Afire::Vector3& position,
        float radius,
        const Afire::Vector3& velocity,
        std::uint16_t categoryBits) {
    Afire::GameObject* ball = world.CreateGameObject();
    ball->AddComponent<Afire::TransformComponent>()->SetTranslation(position);
    auto* sphere = ball->AddComponent<Afire::SphereCollider3DComponent>(radius);
    sphere->SetCategoryBits(categoryBits);
    sphere->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());
    auto* rb = ball->AddComponent<Afire::Rigidbody3DComponent>();
    rb->SetVelocity(velocity);
    return ball;
}

Afire::PhysicsQueryFilter3D DefaultSolidQueryFilter() {
    Afire::PhysicsQueryFilter3D filter{};
    filter.queryCategoryBits = Afire::CollisionFilter3D::DefaultCategory();
    filter.queryMaskBits = Afire::CollisionFilter3D::AllLayersMask();
    filter.hitSolids = true;
    filter.hitTriggers = false;
    return filter;
}

}  // namespace

TEST(PhysicsFixedStepClockTest, VariableModeUsesFrameDelta) {
    Afire::PhysicsFixedStepClock clock{};
    clock.SetFixedTimestepSeconds(0.0F);
    EXPECT_EQ(clock.BeginFrame(0.016F), 1);
    EXPECT_FLOAT_EQ(clock.GetStepDeltaSeconds(), 0.016F);
}

TEST(PhysicsFixedStepClockTest, FixedModeAccumulatesMultipleSteps) {
    Afire::PhysicsFixedStepClock clock{};
    clock.SetFixedTimestepSeconds(1.0F / 60.0F);
    clock.SetMaxStepsPerFrame(4);
    const int steps = clock.BeginFrame(0.05F + 1.0e-4F);
    EXPECT_GE(steps, 2);
    EXPECT_LE(steps, 3);
    EXPECT_FLOAT_EQ(clock.GetStepDeltaSeconds(), 1.0F / 60.0F);
    EXPECT_GT(clock.GetAccumulatorSeconds(), 0.0F);
}

TEST(PhysicsFixedStepClockTest, MaxStepsCapsSpiral) {
    Afire::PhysicsFixedStepClock clock{};
    clock.SetFixedTimestepSeconds(0.01F);
    clock.SetMaxStepsPerFrame(2);
    EXPECT_EQ(clock.BeginFrame(1.0F), 2);
}

TEST(PhysicsQueryWorld3DTest, OverlapSphereHitsStaticFloor) {
    Afire::GameWorld world{};
    AddStaticFloor(world, Afire::Vector3{0.0F, 0.0F, 0.0F}, Afire::Vector3{10.0F, 0.5F, 10.0F});

    Afire::PhysicsQueryWorld3D queries{};
    queries.RebuildStatics(world);

    Afire::Array<Afire::PhysicsQueryHit3D> hits{};
    queries.OverlapSphereStatics(Afire::Vector3{0.0F, 0.5F, 0.0F}, 0.25F, DefaultSolidQueryFilter(), hits);
    EXPECT_EQ(hits.GetSize(), 1u);
    EXPECT_NE(hits[0].owner, nullptr);
}

TEST(PhysicsQueryWorld3DTest, OverlapSphereFindsDynamicRigidbody) {
    Afire::GameWorld world{};
    AddDynamicSphere(
            world,
            Afire::Vector3{2.0F, 1.0F, 0.0F},
            0.5F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Projectile));

    Afire::PhysicsQueryWorld3D queries{};
    queries.RebuildDynamics(world);

    Afire::Array<Afire::PhysicsQueryHitDynamic3D> hits{};
    queries.OverlapSphereDynamics(Afire::Vector3{2.0F, 1.0F, 0.0F}, 0.6F, DefaultSolidQueryFilter(), nullptr, hits);
    EXPECT_EQ(hits.GetSize(), 1u);
}

TEST(PhysicsQueryWorld3DTest, LayerMaskBlocksDynamicOverlap) {
    Afire::GameWorld world{};
    AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, 0.0F},
            0.5F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));

    Afire::PhysicsQueryFilter3D filter{};
    filter.queryCategoryBits = Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player);
    filter.queryMaskBits = Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment);
    filter.hitSolids = true;

    Afire::PhysicsQueryWorld3D queries{};
    queries.RebuildDynamics(world);

    Afire::Array<Afire::PhysicsQueryHitDynamic3D> hits{};
    queries.OverlapSphereDynamics(Afire::Vector3{0.0F, 1.0F, 0.0F}, 1.0F, filter, nullptr, hits);
    EXPECT_EQ(hits.GetSize(), 0u);
}

TEST(PhysicsQueryWorld3DTest, IgnoreObjectSkipsOwner) {
    Afire::GameWorld world{};
    Afire::GameObject* ball = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 2.0F, 0.0F},
            0.4F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::PhysicsQueryWorld3D queries{};
    queries.RebuildDynamics(world);

    Afire::Array<Afire::PhysicsQueryHitDynamic3D> hits{};
    queries.OverlapSphereDynamics(Afire::Vector3{0.0F, 2.0F, 0.0F}, 0.5F, DefaultSolidQueryFilter(), ball, hits);
    EXPECT_EQ(hits.GetSize(), 0u);
}

TEST(PhysicsQueryWorld3DTest, RaycastStaticsHitsBox) {
    Afire::GameWorld world{};
    AddStaticFloor(world, Afire::Vector3{0.0F, 0.0F, 0.0F}, Afire::Vector3{5.0F, 0.5F, 5.0F});

    Afire::PhysicsQueryWorld3D queries{};
    queries.RebuildStatics(world);

    Afire::PhysicsRaycastHit3D hit{};
    const bool ok = queries.RaycastStatics(
            Afire::Vector3{0.0F, 5.0F, 0.0F},
            Afire::Vector3{0.0F, -1.0F, 0.0F},
            20.0F,
            DefaultSolidQueryFilter(),
            hit);
    EXPECT_TRUE(ok);
    EXPECT_FALSE(hit.isDynamicHit);
    EXPECT_NEAR(hit.distanceAlongRay, 4.5F, 0.05F);
}

TEST(PhysicsQueryWorld3DTest, RaycastDynamicsHitsSphere) {
    Afire::GameWorld world{};
    AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 3.0F, 0.0F},
            0.5F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::PhysicsQueryWorld3D queries{};
    queries.RebuildDynamics(world);

    Afire::PhysicsRaycastHit3D hit{};
    const bool ok = queries.RaycastDynamics(
            Afire::Vector3{0.0F, 8.0F, 0.0F},
            Afire::Vector3{0.0F, -1.0F, 0.0F},
            20.0F,
            DefaultSolidQueryFilter(),
            nullptr,
            hit);
    EXPECT_TRUE(ok);
    EXPECT_TRUE(hit.isDynamicHit);
    EXPECT_EQ(hit.staticColliderIndex, Afire::PhysicsRaycastHit3D::kNoStaticColliderIndex);
    EXPECT_NEAR(hit.distanceAlongRay, 4.5F, 0.1F);
}

TEST(PhysicsQueryWorld3DTest, CombinedRaycastPicksNearest) {
    Afire::GameWorld world{};
    AddStaticFloor(world, Afire::Vector3{0.0F, 0.0F, 0.0F}, Afire::Vector3{10.0F, 0.5F, 10.0F});
    AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 2.0F, 0.0F},
            0.5F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::PhysicsQueryWorld3D queries{};
    Afire::PhysicsRaycastHit3D hit{};
    const bool ok = queries.Raycast(
            world,
            Afire::Vector3{0.0F, 5.0F, 0.0F},
            Afire::Vector3{0.0F, -1.0F, 0.0F},
            20.0F,
            DefaultSolidQueryFilter(),
            nullptr,
            hit);
    EXPECT_TRUE(ok);
    EXPECT_TRUE(hit.isDynamicHit);
    EXPECT_LT(hit.distanceAlongRay, 3.5F);
}

TEST(PhysicsQueryWorld3DTest, CharacterControllerIncludedInDynamicCatalog) {
    Afire::GameWorld world{};
    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{1.0F, 0.0F, 0.0F});
    auto* cc = player->AddComponent<Afire::CharacterController3DComponent>(0.5F, Afire::Vector3{0.0F, 0.5F, 0.0F});
    cc->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player));
    cc->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());

    Afire::PhysicsQueryWorld3D queries{};
    queries.RebuildDynamics(world);

    Afire::Array<Afire::PhysicsQueryHitDynamic3D> hits{};
    queries.OverlapSphereDynamics(Afire::Vector3{1.0F, 0.5F, 0.0F}, 0.6F, DefaultSolidQueryFilter(), nullptr, hits);
    EXPECT_EQ(hits.GetSize(), 1u);
    EXPECT_EQ(hits[0].owner, player);
}

TEST(PhysicsWorld3DTest, FixedTimestepRunsDeterministicSteps) {
    Afire::GameWorld world{};
    AddStaticFloor(world, Afire::Vector3{0.0F, -0.5F, 0.0F}, Afire::Vector3{20.0F, 0.5F, 20.0F});
    Afire::GameObject* ball = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 5.0F, 0.0F},
            0.25F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::PhysicsWorld3D sim{};
    sim.GetSettings().gravityY = -10.0F;
    sim.GetSettings().fixedSimulationTimestep = 1.0F / 60.0F;
    sim.GetSettings().maxFixedSimulationStepsPerFrame = 8;
    sim.GetSettings().substeps = 1;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.05F;
    sim.Simulate(world, timing);

    const Afire::Vector3 pos = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation;
    EXPECT_LT(pos.y, 5.0F);
}

TEST(PhysicsWorld3DTest, FastBallDoesNotTunnelThroughFloor) {
    Afire::GameWorld world{};
    AddStaticFloor(world, Afire::Vector3{0.0F, 0.0F, 0.0F}, Afire::Vector3{20.0F, 0.5F, 20.0F});
    Afire::GameObject* ball = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.5F, 0.0F},
            0.2F,
            Afire::Vector3{0.0F, -24.0F, 0.0F},
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::PhysicsWorld3D sim{};
    sim.GetSettings().gravityY = 0.0F;
    sim.GetSettings().sweptStaticCcdBinaryIterations = 12;
    sim.GetSettings().substeps = 1;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.05F;
    sim.Simulate(world, timing);

    const float y = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.y;
    EXPECT_GE(y, 0.45F);
}

TEST(PhysicsWorld3DTest, DynamicCcdSlowsBallAgainstMovingObstacle) {
    Afire::GameWorld world{};
    AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, 0.0F},
            0.6F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::GameObject* ball = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, -3.0F},
            0.2F,
            Afire::Vector3{0.0F, 0.0F, 120.0F},
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::PhysicsWorld3D sim{};
    sim.GetSettings().gravityY = 0.0F;
    sim.GetSettings().sweptDynamicCcdBinaryIterations = 10;
    sim.GetSettings().sweptStaticCcdBinaryIterations = 0;
    sim.GetSettings().substeps = 1;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.02F;
    sim.Simulate(world, timing);

    const Afire::Vector3 ballPos = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation;
    EXPECT_GT(ballPos.z, -2.5F);
}

TEST(PhysicsWorld3DTest, DynamicCcdClampsRelativeMotionAgainstClosingPartner) {
    // Partner moves toward the ball; stationary-partner CCD would miss the TOI.
    Afire::GameWorld world{};
    AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, 0.5F},
            0.6F,
            Afire::Vector3{0.0F, 0.0F, -100.0F},
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::GameObject* ball = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, -2.0F},
            0.2F,
            Afire::Vector3{0.0F, 0.0F, 50.0F},
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::PhysicsWorld3D sim{};
    sim.GetSettings().gravityY = 0.0F;
    sim.GetSettings().sweptDynamicCcdBinaryIterations = 12;
    sim.GetSettings().sweptStaticCcdBinaryIterations = 0;
    sim.GetSettings().resolveIterations = 0;
    sim.GetSettings().substeps = 1;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.02F;
    sim.Simulate(world, timing);

    const float ballZ = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.z;
    EXPECT_LT(ballZ, -1.05F);
    EXPECT_GT(ballZ, -1.85F);
}

TEST(PhysicsWorld3DTest, DynamicCcdRespectsLayerFilter) {
    Afire::GameWorld world{};
    Afire::GameObject* obstacle = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, 0.0F},
            0.6F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));
    obstacle->GetComponent<Afire::SphereCollider3DComponent>()->SetMaskBits(
            Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));

    Afire::GameObject* ball = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, -3.0F},
            0.2F,
            Afire::Vector3{0.0F, 0.0F, 120.0F},
            Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Projectile));
    ball->GetComponent<Afire::SphereCollider3DComponent>()->SetMaskBits(
            Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));

    Afire::PhysicsWorld3D sim{};
    sim.GetSettings().gravityY = 0.0F;
    sim.GetSettings().sweptDynamicCcdBinaryIterations = 10;
    sim.GetSettings().sweptStaticCcdBinaryIterations = 0;
    sim.GetSettings().substeps = 1;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.02F;
    sim.Simulate(world, timing);

    const float ballZ = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.z;
    EXPECT_GT(ballZ, -1.0F);
}

TEST(PhysicsWorld3DTest, DynamicCcdHonorsContinuousCollisionFlag) {
    Afire::GameWorld world{};
    AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, 0.0F},
            0.6F,
            Afire::Vector3::Zero,
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::GameObject* ball = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 1.0F, -3.0F},
            0.2F,
            Afire::Vector3{0.0F, 0.0F, 120.0F},
            Afire::CollisionFilter3D::DefaultCategory());
    ball->GetComponent<Afire::Rigidbody3DComponent>()->SetContinuousCollision(false);

    Afire::PhysicsWorld3D sim{};
    sim.GetSettings().gravityY = 0.0F;
    sim.GetSettings().sweptDynamicCcdBinaryIterations = 10;
    sim.GetSettings().sweptStaticCcdBinaryIterations = 0;
    sim.GetSettings().substeps = 1;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.02F;
    sim.Simulate(world, timing);

    const float ballZ = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.z;
    EXPECT_GT(ballZ, -1.0F);
}

TEST(PhysicsWorld3DTest, DynamicCcdSlowsBallAgainstCharacterController) {
    Afire::GameWorld world{};
    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 0.0F, 0.0F});
    auto* cc = player->AddComponent<Afire::CharacterController3DComponent>(0.5F, Afire::Vector3{0.0F, 0.5F, 0.0F});
    cc->SetCategoryBits(Afire::CollisionFilter3D::DefaultCategory());
    cc->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());

    Afire::GameObject* ball = AddDynamicSphere(
            world,
            Afire::Vector3{0.0F, 0.5F, -3.0F},
            0.2F,
            Afire::Vector3{0.0F, 0.0F, 120.0F},
            Afire::CollisionFilter3D::DefaultCategory());

    Afire::PhysicsWorld3D sim{};
    sim.GetSettings().gravityY = 0.0F;
    sim.GetSettings().sweptDynamicCcdBinaryIterations = 10;
    sim.GetSettings().sweptStaticCcdBinaryIterations = 0;
    sim.GetSettings().ccdAgainstCharacterControllers = true;
    sim.GetSettings().substeps = 1;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.02F;
    sim.Simulate(world, timing);

    const float ballZ = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.z;
    EXPECT_GT(ballZ, -2.5F);
}

TEST(PhysicsSubsystemTest, Simulate3DSyncsQueryCellSize) {
    Afire::GameWorld world{};
    Afire::PhysicsSubsystem physics{};
    physics.GetWorld3D().SetBroadPhaseCellSize(3.5F);
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.016F;
    physics.Simulate3D(world, timing);
    EXPECT_FLOAT_EQ(physics.GetQueries3D().GetCellWorldSize(), 3.5F);
}

TEST(PhysicsShowcaseRegressionTest, CharacterControllerWalksOnFloor) {
    Afire::GameWorld world{};
    AddStaticFloor(world, Afire::Vector3{0.0F, 0.0F, 0.0F}, Afire::Vector3{32.0F, 0.18F, 32.0F});

    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 0.55F, -4.0F});
    auto* cc = player->AddComponent<Afire::CharacterController3DComponent>(0.38F, Afire::Vector3{0.0F, 0.92F, 0.0F});
    cc->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player));
    cc->SetMaskBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));

    Afire::PhysicsSubsystem physics{};
    physics.GetWorld3D().GetSettings().gravityY = -18.0F;
    physics.GetCharacterController3D().GetSettings().gravityY = -18.0F;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;
    for (int i = 0; i < 240; ++i) {
        cc->SetMoveInput({0.0F, 0.0F, 6.0F});
        physics.SimulateAll3D(world, timing);
        ++timing.frameIndex;
    }

    const float z = player->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.z;
    EXPECT_GT(z, -2.0F);
}
