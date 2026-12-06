#include "spark/ecs/components/world/LevelPortalComponent.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/level/LevelPortal.hpp"

#include <gtest/gtest.h>

TEST(LevelPortalTest, ParsesPortalEntityName) {
    const Spark::LevelPortal portal =
            Spark::LevelPortal::ParseObjectName("Portal|scenes/fps_indoor_bunker.sparkscene|Player");
    EXPECT_TRUE(portal.IsValid());
    EXPECT_STREQ(portal.GetScenePath().CStr(), "scenes/fps_indoor_bunker.sparkscene");
    EXPECT_STREQ(portal.GetSpawnName().CStr(), "Player");
}

TEST(LevelPortalTest, RejectsNonPortalNames) {
    const Spark::LevelPortal portal = Spark::LevelPortal::ParseObjectName("BunkerDoor");
    EXPECT_FALSE(portal.IsValid());
}

TEST(LevelPortalTest, ResolvesLevelPortalComponent) {
    Spark::GameWorld world{};
    Spark::GameObject* gate = world.Entities().Create();
    gate->GetName() = Spark::Utf8String("GateVisual");
    auto* portalComponent = gate->AddComponent<Spark::LevelPortalComponent>();
    portalComponent->SetDestinationScenePath("scenes/fps_indoor_bunker.sparkscene");
    portalComponent->SetSpawnName("Player");

    const Spark::LevelPortal portal = Spark::LevelPortal::TryResolve(*gate);
    EXPECT_TRUE(portal.IsValid());
    EXPECT_STREQ(portal.GetScenePath().CStr(), "scenes/fps_indoor_bunker.sparkscene");
}