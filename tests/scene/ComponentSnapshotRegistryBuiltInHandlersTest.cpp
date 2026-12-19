#include <gtest/gtest.h>

#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"

TEST(ComponentSnapshotRegistryBuiltInHandlersTest, CoreGameplayHandlersAreRegistered) {
    const Afire::ComponentSnapshotRegistry& registry = Afire::ComponentSnapshotRegistry::Default();
    EXPECT_NE(registry.Find(Afire::ComponentKind::Rigidbody2D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::SpawnPoint), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::AiAgent), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::NavMeshAgent), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::CharacterController2D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::TriggerVolume2D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::PerceptionSensor), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::TilemapMapSource), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::LevelPortal), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::LevelPresentation), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::EncounterMarker), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::Interactable), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::Pickup), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::GameplayTeam), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::CombatHurtFlash3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::SpawnPoint2D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::Hurtbox3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::PhysicsLayer3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::HitscanWeapon3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::AmmoGrant3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::CheckpointVolume3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::DamageZone3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::ShootingTarget3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::Projectile3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::Usable3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::WeaponPickup3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::WeaponLoadout3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::EnemySpawnPoint3D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::ObjectiveMarker), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::DamageZone2D), nullptr);
}

TEST(ComponentSnapshotRegistryBuiltInHandlersTest, GameFlowHandlersAreRegistered) {
    const Afire::ComponentSnapshotRegistry& registry = Afire::ComponentSnapshotRegistry::Default();
    EXPECT_NE(registry.Find(Afire::ComponentKind::GameState), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::InputActionMap), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::PlayerInput), nullptr);
}