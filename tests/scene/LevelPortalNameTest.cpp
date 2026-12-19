#include "afire/ecs/components/world/LevelPortalComponent.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/level/LevelPortal.hpp"

#include <gtest/gtest.h>

TEST(LevelPortalTest, ParsesPortalEntityName) {
    const Afire::LevelPortal portal =
            Afire::LevelPortal::ParseObjectName("Portal|scenes/fps_indoor_bunker.afirescene|Player");
    EXPECT_TRUE(portal.IsValid());
    EXPECT_STREQ(portal.GetScenePath().CStr(), "scenes/fps_indoor_bunker.afirescene");
    EXPECT_STREQ(portal.GetSpawnName().CStr(), "Player");
}

TEST(LevelPortalTest, RejectsNonPortalNames) {
    const Afire::LevelPortal portal = Afire::LevelPortal::ParseObjectName("BunkerDoor");
    EXPECT_FALSE(portal.IsValid());
}

TEST(LevelPortalTest, ResolvesLevelPortalComponent) {
    Afire::GameWorld world{};
    Afire::GameObject* gate = world.Entities().Create();
    gate->GetName() = Afire::Utf8String("GateVisual");
    auto* portalComponent = gate->AddComponent<Afire::LevelPortalComponent>();
    portalComponent->SetDestinationScenePath("scenes/fps_indoor_bunker.afirescene");
    portalComponent->SetSpawnName("Player");

    const Afire::LevelPortal portal = Afire::LevelPortal::TryResolve(*gate);
    EXPECT_TRUE(portal.IsValid());
    EXPECT_STREQ(portal.GetScenePath().CStr(), "scenes/fps_indoor_bunker.afirescene");
}