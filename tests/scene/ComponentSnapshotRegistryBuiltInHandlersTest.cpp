#include <gtest/gtest.h>

#include "spark/scene/serialization/ComponentSnapshotRegistry.hpp"

TEST(ComponentSnapshotRegistryBuiltInHandlersTest, CoreGameplayHandlersAreRegistered) {
    const Spark::ComponentSnapshotRegistry& registry = Spark::ComponentSnapshotRegistry::Default();
    EXPECT_NE(registry.Find(Spark::ComponentKind::Rigidbody2D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::SpawnPoint), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::AiAgent), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::NavMeshAgent), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::CharacterController2D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::TriggerVolume2D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::PerceptionSensor), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::TilemapMapSource), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::LevelPortal), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::LevelPresentation), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::EncounterMarker), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::Interactable), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::Pickup), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::GameplayTeam), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::CombatHurtFlash3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::SpawnPoint2D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::Hurtbox3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::PhysicsLayer3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::HitscanWeapon3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::AmmoGrant3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::CheckpointVolume3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::DamageZone3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::ShootingTarget3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::Projectile3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::Usable3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::WeaponPickup3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::WeaponLoadout3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::EnemySpawnPoint3D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::ObjectiveMarker), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::DamageZone2D), nullptr);
}

TEST(ComponentSnapshotRegistryBuiltInHandlersTest, GameFlowHandlersAreRegistered) {
    const Spark::ComponentSnapshotRegistry& registry = Spark::ComponentSnapshotRegistry::Default();
    EXPECT_NE(registry.Find(Spark::ComponentKind::GameState), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::InputActionMap), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::PlayerInput), nullptr);
}