#include <gtest/gtest.h>

#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/gameplay/AmmoGrant3DComponent.hpp"
#include "spark/ecs/components/gameplay/Usable3DComponent.hpp"
#include "spark/ecs/components/gameplay/WeaponPickup3DComponent.hpp"
#include "spark/ecs/components/world/LevelPortalComponent.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "spark/scene/serialization/IComponentSnapshotHandler.hpp"

namespace {

void RoundTripComponent(
        Spark::GameObject& source,
        Spark::GameObject& restored,
        const Spark::ComponentKind kind) {
    const Spark::IComponentSnapshotHandler* handler = Spark::ComponentSnapshotRegistry::Default().Find(kind);
    ASSERT_NE(handler, nullptr);
    Spark::SceneCaptureContext captureCtx{};
    Spark::ComponentRecord captured{};
    ASSERT_TRUE(handler->TryCapture(source, captureCtx, captured));

    Spark::GameWorld restoreWorld{};
    Spark::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = "assets";
    applyCtx.assetLoader = &restoreWorld.Assets().Loader();
    ASSERT_TRUE(handler->TryRestore(restored, captured, restoreWorld, applyCtx));
}

}  // namespace

TEST(FpsGameplaySnapshotRoundTripTest, AmmoGrantAndWeaponPickupPreserveOnceFlags) {
    Spark::GameWorld world{};
    Spark::GameObject* source = world.CreateGameObject();
    Spark::GameObject* restored = world.CreateGameObject();

    Spark::AmmoGrant3DComponent* ammo = source->AddComponent<Spark::AmmoGrant3DComponent>();
    ammo->SetMagazineAmmo(8);
    ammo->SetReserveAmmo(16);
    ammo->SetDestroyOwnerOnGrant(false);
    ammo->SetGrantOnce(false);
    ammo->SetEnabled(true);

    Spark::WeaponPickup3DComponent* pickup = source->AddComponent<Spark::WeaponPickup3DComponent>();
    pickup->SetWeaponId("shotgun");
    pickup->SetUseTemplateFromOwner(true);
    pickup->SetDestroyOwnerOnPickup(false);
    pickup->SetPickupOnce(false);

    RoundTripComponent(*source, *restored, Spark::ComponentKind::AmmoGrant3D);
    RoundTripComponent(*source, *restored, Spark::ComponentKind::WeaponPickup3D);

    const Spark::AmmoGrant3DComponent* restoredAmmo = restored->GetComponent<Spark::AmmoGrant3DComponent>();
    ASSERT_NE(restoredAmmo, nullptr);
    EXPECT_EQ(restoredAmmo->GetMagazineAmmo(), 8);
    EXPECT_EQ(restoredAmmo->GetReserveAmmo(), 16);
    EXPECT_FALSE(restoredAmmo->GetGrantOnce());

    const Spark::WeaponPickup3DComponent* restoredPickup = restored->GetComponent<Spark::WeaponPickup3DComponent>();
    ASSERT_NE(restoredPickup, nullptr);
    EXPECT_STREQ(restoredPickup->GetWeaponId().CStr(), "shotgun");
    EXPECT_FALSE(restoredPickup->GetPickupOnce());
}

TEST(FpsGameplaySnapshotRoundTripTest, LevelPortalPreservesRequireInteract) {
    Spark::GameWorld world{};
    Spark::GameObject* source = world.CreateGameObject();
    Spark::GameObject* restored = world.CreateGameObject();

    Spark::LevelPortalComponent* portal = source->AddComponent<Spark::LevelPortalComponent>();
    portal->SetDestinationScenePath("scenes/fps_indoor_bunker.sparkscene");
    portal->SetSpawnName("Player");
    portal->SetProximityRadiusM(2.5F);
    portal->SetEnabled(true);
    portal->SetRequireInteract(true);

    RoundTripComponent(*source, *restored, Spark::ComponentKind::LevelPortal);

    const Spark::LevelPortalComponent* restoredPortal = restored->GetComponent<Spark::LevelPortalComponent>();
    ASSERT_NE(restoredPortal, nullptr);
    EXPECT_STREQ(restoredPortal->GetDestinationScenePath().CStr(), "scenes/fps_indoor_bunker.sparkscene");
    EXPECT_TRUE(restoredPortal->GetRequireInteract());
    EXPECT_FLOAT_EQ(restoredPortal->GetProximityRadiusM(), 2.5F);
}

TEST(FpsGameplaySnapshotRoundTripTest, Usable3DRoundTripsKeyAndEnabled) {
    Spark::GameWorld world{};
    Spark::GameObject* source = world.CreateGameObject();
    Spark::GameObject* restored = world.CreateGameObject();

    Spark::Usable3DComponent* usable = source->AddComponent<Spark::Usable3DComponent>();
    usable->SetUseKeyCode(69);
    usable->SetEnabled(true);

    RoundTripComponent(*source, *restored, Spark::ComponentKind::Usable3D);

    const Spark::Usable3DComponent* restoredUsable = restored->GetComponent<Spark::Usable3DComponent>();
    ASSERT_NE(restoredUsable, nullptr);
    EXPECT_EQ(restoredUsable->GetUseKeyCode(), 69);
    EXPECT_TRUE(restoredUsable->IsEnabled());
}
