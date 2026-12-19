#include <gtest/gtest.h>

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/gameplay/AmmoGrant3DComponent.hpp"
#include "afire/ecs/components/gameplay/Usable3DComponent.hpp"
#include "afire/ecs/components/gameplay/WeaponPickup3DComponent.hpp"
#include "afire/ecs/components/world/LevelPortalComponent.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "afire/scene/serialization/IComponentSnapshotHandler.hpp"

namespace {

void RoundTripComponent(
        Afire::GameObject& source,
        Afire::GameObject& restored,
        const Afire::ComponentKind kind) {
    const Afire::IComponentSnapshotHandler* handler = Afire::ComponentSnapshotRegistry::Default().Find(kind);
    ASSERT_NE(handler, nullptr);
    Afire::SceneCaptureContext captureCtx{};
    Afire::ComponentRecord captured{};
    ASSERT_TRUE(handler->TryCapture(source, captureCtx, captured));

    Afire::GameWorld restoreWorld{};
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = "assets";
    applyCtx.assetLoader = &restoreWorld.Assets().Loader();
    ASSERT_TRUE(handler->TryRestore(restored, captured, restoreWorld, applyCtx));
}

}  // namespace

TEST(FpsGameplaySnapshotRoundTripTest, AmmoGrantAndWeaponPickupPreserveOnceFlags) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();

    Afire::AmmoGrant3DComponent* ammo = source->AddComponent<Afire::AmmoGrant3DComponent>();
    ammo->SetMagazineAmmo(8);
    ammo->SetReserveAmmo(16);
    ammo->SetDestroyOwnerOnGrant(false);
    ammo->SetGrantOnce(false);
    ammo->SetEnabled(true);

    Afire::WeaponPickup3DComponent* pickup = source->AddComponent<Afire::WeaponPickup3DComponent>();
    pickup->SetWeaponId("shotgun");
    pickup->SetUseTemplateFromOwner(true);
    pickup->SetDestroyOwnerOnPickup(false);
    pickup->SetPickupOnce(false);

    RoundTripComponent(*source, *restored, Afire::ComponentKind::AmmoGrant3D);
    RoundTripComponent(*source, *restored, Afire::ComponentKind::WeaponPickup3D);

    const Afire::AmmoGrant3DComponent* restoredAmmo = restored->GetComponent<Afire::AmmoGrant3DComponent>();
    ASSERT_NE(restoredAmmo, nullptr);
    EXPECT_EQ(restoredAmmo->GetMagazineAmmo(), 8);
    EXPECT_EQ(restoredAmmo->GetReserveAmmo(), 16);
    EXPECT_FALSE(restoredAmmo->GetGrantOnce());

    const Afire::WeaponPickup3DComponent* restoredPickup = restored->GetComponent<Afire::WeaponPickup3DComponent>();
    ASSERT_NE(restoredPickup, nullptr);
    EXPECT_STREQ(restoredPickup->GetWeaponId().CStr(), "shotgun");
    EXPECT_FALSE(restoredPickup->GetPickupOnce());
}

TEST(FpsGameplaySnapshotRoundTripTest, LevelPortalPreservesRequireInteract) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();

    Afire::LevelPortalComponent* portal = source->AddComponent<Afire::LevelPortalComponent>();
    portal->SetDestinationScenePath("scenes/fps_indoor_bunker.afirescene");
    portal->SetSpawnName("Player");
    portal->SetProximityRadiusM(2.5F);
    portal->SetEnabled(true);
    portal->SetRequireInteract(true);

    RoundTripComponent(*source, *restored, Afire::ComponentKind::LevelPortal);

    const Afire::LevelPortalComponent* restoredPortal = restored->GetComponent<Afire::LevelPortalComponent>();
    ASSERT_NE(restoredPortal, nullptr);
    EXPECT_STREQ(restoredPortal->GetDestinationScenePath().CStr(), "scenes/fps_indoor_bunker.afirescene");
    EXPECT_TRUE(restoredPortal->GetRequireInteract());
    EXPECT_FLOAT_EQ(restoredPortal->GetProximityRadiusM(), 2.5F);
}

TEST(FpsGameplaySnapshotRoundTripTest, Usable3DRoundTripsKeyAndEnabled) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();

    Afire::Usable3DComponent* usable = source->AddComponent<Afire::Usable3DComponent>();
    usable->SetUseKeyCode(69);
    usable->SetEnabled(true);

    RoundTripComponent(*source, *restored, Afire::ComponentKind::Usable3D);

    const Afire::Usable3DComponent* restoredUsable = restored->GetComponent<Afire::Usable3DComponent>();
    ASSERT_NE(restoredUsable, nullptr);
    EXPECT_EQ(restoredUsable->GetUseKeyCode(), 69);
    EXPECT_TRUE(restoredUsable->IsEnabled());
}
