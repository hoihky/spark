#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/ecs/components/physics/3d/PhysicsContactListener3DComponent.hpp"
#include "afire/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "afire/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "afire/physics/3d/colliders/PhysicsCollider3DFilter.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/physics/3d/CollisionFilter3D.hpp"
#include "afire/physics/3d/PhysicsBodyHandoff3D.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/physics/3d/simulation/PhysicsSimulationRecorder3D.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/query/ScenePhysicsRaycast3D.hpp"

namespace {

Afire::GameObject* AddFloor(Afire::GameWorld& world) {
    Afire::GameObject* floor = world.CreateGameObject();
    floor->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 0.0F, 0.0F});
    auto* box = floor->AddComponent<Afire::BoxCollider3DComponent>(Afire::Vector3{10.0F, 0.5F, 10.0F});
    box->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));
    box->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());
    return floor;
}

}  // namespace

TEST(TriggerVolume3DTier2Test, StayFiresWhileOverlapping) {
    Afire::GameWorld world{};
    Afire::GameObject* zone = world.CreateGameObject();
    zone->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 0.0F, 0.0F});
    auto* trigger = zone->AddComponent<Afire::TriggerVolume3DComponent>(
            Afire::TriggerVolume3DShape::Box, Afire::Vector3{2.0F, 2.0F, 2.0F});
    trigger->SetCategoryBits(Afire::CollisionFilter3D::AllLayersMask());
    trigger->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());

    Afire::GameObject* probe = world.CreateGameObject();
    probe->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 0.0F, 0.0F});
    probe->AddComponent<Afire::SphereCollider3DComponent>(0.4F);

    int enterCount = 0;
    int stayCount = 0;
    trigger->SetOnEnter([&](Afire::GameObject&) { ++enterCount; });
    trigger->SetOnStay([&](Afire::GameObject&) { ++stayCount; });

    Afire::PhysicsSubsystem physics{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.016F;
    physics.SimulateTriggerVolumes3D(world, timing);
    physics.SimulateTriggerVolumes3D(world, timing);

    EXPECT_EQ(enterCount, 1);
    EXPECT_EQ(stayCount, 1);
}

TEST(TriggerVolume3DTier2Test, CharacterControllerUsesPlayerLayerForFilters) {
    Afire::GameWorld world{};
    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>();
    auto* cc = player->AddComponent<Afire::CharacterController3DComponent>(0.4F);
    cc->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player));
    cc->SetMaskBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));

    const Afire::ColliderFilter filter = Afire::PhysicsCollider3DFilter::Resolve(*player);
    EXPECT_EQ(filter.categoryBits, cc->GetCategoryBits());
    EXPECT_EQ(filter.maskBits, cc->GetMaskBits());
}

TEST(TriggerVolume3DTier2Test, LayerMaskBlocksProbe) {
    Afire::GameWorld world{};
    Afire::GameObject* zone = world.CreateGameObject();
    zone->AddComponent<Afire::TransformComponent>();
    auto* trigger = zone->AddComponent<Afire::TriggerVolume3DComponent>(
            Afire::TriggerVolume3DShape::Sphere, Afire::Vector3{1.0F, 1.0F, 1.0F});
    trigger->SetShape(Afire::TriggerVolume3DShape::Sphere);
    trigger->SetRadius(2.0F);
    trigger->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Trigger));
    trigger->SetMaskBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player));

    Afire::GameObject* enemy = world.CreateGameObject();
    enemy->AddComponent<Afire::TransformComponent>();
    auto* sphere = enemy->AddComponent<Afire::SphereCollider3DComponent>(0.5F);
    sphere->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));
    sphere->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());

    EXPECT_FALSE(trigger->IsOverlapping(*enemy));

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.016F;
    Afire::PhysicsSubsystem physics{};
    physics.SimulateTriggerVolumes3D(world, timing);
    EXPECT_FALSE(trigger->IsOverlapping(*enemy));
}

TEST(PhysicsContactTier2Test, ListenerReceivesFloorContactOncePerDispatch) {
    Afire::GameWorld world{};
    AddFloor(world);

    Afire::GameObject* ball = world.CreateGameObject();
    ball->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 1.0F, 0.0F});
    ball->AddComponent<Afire::SphereCollider3DComponent>(0.35F);
    auto* rb = ball->AddComponent<Afire::Rigidbody3DComponent>();
    rb->SetVelocity(Afire::Vector3{0.0F, -2.0F, 0.0F});

    int contactCount = 0;
    ball->AddComponent<Afire::PhysicsContactListener3DComponent>()->SetContactHandler(
            [&](const Afire::PhysicsContactReport3D& report) {
                if (report.otherIsStatic) {
                    ++contactCount;
                }
            });

    Afire::PhysicsSubsystem physics{};
    physics.GetWorld3D().GetContactBroadcaster().SetEnabled(true);
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.05F;
    physics.Simulate3D(world, timing);
    EXPECT_GE(contactCount, 1);
    EXPECT_LE(contactCount, 8);
}

TEST(PhysicsBodyHandoffTier2Test, AttachedBodyFollowsCarrier) {
    Afire::GameWorld world{};
    Afire::GameObject* carrier = world.CreateGameObject();
    carrier->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{1.0F, 2.0F, 0.0F});

    Afire::GameObject* crate = world.CreateGameObject();
    crate->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 0.0F, 0.0F});
    crate->AddComponent<Afire::SphereCollider3DComponent>(0.3F);
    crate->AddComponent<Afire::Rigidbody3DComponent>();

    Afire::PhysicsBodyHandoff3D::AttachRigidbodyToCarrier(world, *crate, *carrier, Afire::Vector3{0.0F, 0.5F, 0.0F});

    carrier->GetComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{4.0F, 2.0F, 0.0F});
    Afire::PhysicsBodyHandoff3D::SynchronizeAttachedBodies(world);

    const Afire::Vector3 pos = crate->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation;
    EXPECT_NEAR(pos.x, 4.0F, 0.05F);
    EXPECT_NEAR(pos.y, 2.5F, 0.05F);
}

TEST(PhysicsBodyHandoffTier2Test, ReleaseRestoresDynamicMotion) {
    Afire::GameWorld world{};
    Afire::GameObject* carrier = world.CreateGameObject();
    carrier->AddComponent<Afire::TransformComponent>();

    Afire::GameObject* crate = world.CreateGameObject();
    crate->AddComponent<Afire::TransformComponent>();
    crate->AddComponent<Afire::SphereCollider3DComponent>(0.3F);
    auto* rb = crate->AddComponent<Afire::Rigidbody3DComponent>();

    Afire::PhysicsBodyHandoff3D::AttachRigidbodyToCarrier(world, *crate, *carrier, Afire::Vector3::Zero);
    EXPECT_EQ(rb->GetBodyType(), Afire::RigidbodyBodyType3D::Kinematic);

    Afire::PhysicsBodyHandoff3D::ReleaseRigidbody(*crate, Afire::Vector3{0.0F, 5.0F, 0.0F});
    EXPECT_EQ(rb->GetBodyType(), Afire::RigidbodyBodyType3D::Dynamic);
    EXPECT_FLOAT_EQ(rb->GetVelocity().y, 5.0F);
}

TEST(PhysicsBodyHandoffTier2Test, ReleasedBodyTranslatesAfterSimulation) {
    Afire::GameWorld world{};
    Afire::GameObject* floor = world.CreateGameObject();
    floor->AddComponent<Afire::TransformComponent>();
    floor->AddComponent<Afire::BoxCollider3DComponent>(Afire::Vector3{10.0F, 0.5F, 10.0F}, Afire::Vector3{0.0F, 0.5F, 0.0F});
    floor->AddComponent<Afire::Rigidbody3DComponent>(Afire::RigidbodyBodyType3D::Static, 1.0F);

    Afire::GameObject* carrier = world.CreateGameObject();
    carrier->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 2.0F, 0.0F});

    Afire::GameObject* crate = world.CreateGameObject();
    crate->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 2.0F, 0.0F});
    crate->AddComponent<Afire::SphereCollider3DComponent>(0.3F);
    crate->AddComponent<Afire::Rigidbody3DComponent>();

    Afire::PhysicsBodyHandoff3D::AttachRigidbodyToCarrier(world, *crate, *carrier, Afire::Vector3::Zero);
    Afire::PhysicsBodyHandoff3D::ReleaseRigidbody(*crate, Afire::Vector3{0.0F, 0.0F, 8.0F});

    const float startZ = crate->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.z;

    Afire::PhysicsSubsystem physics{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;
    for (int i = 0; i < 30; ++i) {
        physics.Simulate3D(world, timing);
    }

    const float endZ = crate->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.z;
    EXPECT_GT(endZ, startZ + 0.5F);
}

TEST(PhysicsSimulationDomainTier2Test, PausedSimulationDoesNotIntegrate) {
    Afire::GameWorld world{};
    AddFloor(world);

    Afire::GameObject* ball = world.CreateGameObject();
    ball->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 3.0F, 0.0F});
    ball->AddComponent<Afire::SphereCollider3DComponent>(0.25F);
    auto* rb = ball->AddComponent<Afire::Rigidbody3DComponent>();
    rb->SetVelocity(Afire::Vector3{0.0F, -10.0F, 0.0F});

    Afire::PhysicsSubsystem physics{};
    physics.GetSimulationDomain3D().SetAdvanceMode(Afire::PhysicsSimulationDomain3D::AdvanceMode::Paused);

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.1F;
    physics.Simulate3D(world, timing);

    EXPECT_FLOAT_EQ(ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.y, 3.0F);
}

TEST(PhysicsSimulationDomainTier2Test, ReplayBufferCapturesAndRestores) {
    Afire::GameWorld world{};
    Afire::GameObject* ball = world.CreateGameObject();
    ball->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 2.0F, 0.0F});
    ball->AddComponent<Afire::SphereCollider3DComponent>(0.3F);
    auto* rb = ball->AddComponent<Afire::Rigidbody3DComponent>();
    rb->SetVelocity(Afire::Vector3{1.0F, 0.0F, 0.0F});

    Afire::PhysicsSubsystem physics{};
    physics.GetWorld3D().GetSettings().gravityY = 0.0F;
    auto& domain = physics.GetSimulationDomain3D();
    domain.SetRecordingEnabled(true);
    domain.GetReplayBuffer().SetCapacity(8);

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.05F;
    physics.Simulate3D(world, timing);
    const float recordedX = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.x;
    ball->GetComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{9.0F, 2.0F, 0.0F});

    EXPECT_TRUE(physics.PlaybackPhysics3DFrame(world, 0));
    EXPECT_NEAR(ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.x, recordedX, 0.05F);
}

TEST(ScenePhysicsRaycastTier2Test, PhysicsHitWinsWhenCloserThanMesh) {
    Afire::Scene scene{};
    Afire::GameWorld& world = scene.GetWorld();

    AddFloor(world);

    Afire::PhysicsSubsystem physics{};
    Afire::ScenePhysicsRaycast3D unified{scene};
    unified.SetPhysicsQueries(&physics.GetQueries3D());

    Afire::SceneRay ray{};
    ray.origin = Afire::Vector3{0.0F, 5.0F, 0.0F};
    ray.direction = Afire::Vector3{0.0F, -1.0F, 0.0F};
    ray.tMax = 20.0F;

    Afire::SceneRaycastHit hit{};
    Afire::SceneRaycastOptions sceneOpts{};
    sceneOpts.pickRigidMeshes = false;
    sceneOpts.pickSkinnedMeshes = false;

    Afire::PhysicsQueryFilter3D filter{};
    filter.queryCategoryBits = Afire::CollisionFilter3D::DefaultCategory();
    filter.queryMaskBits = Afire::CollisionFilter3D::AllLayersMask();

    const bool ok = unified.RaycastClosest(world, ray, hit, sceneOpts, filter, nullptr);
    EXPECT_TRUE(ok);
    EXPECT_NE(hit.object, nullptr);
    EXPECT_LT(hit.distance, 5.0F);
}
