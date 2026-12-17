#include "spark/ecs/components/gameplay/AmmoGrant3DComponent.hpp"
#include "spark/ecs/components/gameplay/InteractableComponent.hpp"
#include "spark/ecs/components/gameplay/Usable3DComponent.hpp"
#include "spark/ecs/components/world/EncounterMarkerComponent.hpp"
#include "spark/ecs/components/world/LevelPortalComponent.hpp"
#include "spark/ecs/components/world/LevelPresentationComponent.hpp"
#include "spark/ecs/components/world/ObjectiveMarkerComponent.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"
#include "spark/scene/assets/ScenePathResolver.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/load/SceneManager.hpp"
#include "spark/scene/level/LevelMapRuntime.hpp"
#include "spark/scene/level/LevelPortal.hpp"
#include "spark/scene/level/LevelTransitionSpec.hpp"

#include <gtest/gtest.h>

TEST(FpsCampaignSceneComponentsTest, OutdoorSceneLoadsAuthoredComponents) {
    Spark::GameWorld world{};
    Spark::SceneManager scenes{world};
    const Spark::Utf8String path =
            Spark::ScenePathResolver::ResolveReadablePath("scenes/fps_outdoor.sparkscene");
    ASSERT_FALSE(path.IsEmpty());

    Spark::SceneLoadOptions options{};
    options.assetsRoot = Spark::ScenePathResolver::AssetsRoot();
    const Spark::SceneInstanceId id = scenes.LoadSceneFromFile(path.CStr(), options);
    ASSERT_NE(id, Spark::kInvalidSceneInstanceId);

    bool foundPortal = false;
    bool foundRequireInteractPortal = false;
    bool foundPresentation = false;
    bool foundEncounter = false;
    bool foundAmmo = false;
    bool foundObjective = false;
    bool foundDoorUsable = false;
    world.Entities().ForEach([&](Spark::GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != id) {
            return;
        }
        if (const auto* portal = object->GetComponent<Spark::LevelPortalComponent>()) {
            foundPortal = true;
            const Spark::LevelPortal resolved = Spark::LevelPortal::TryResolve(*object);
            EXPECT_TRUE(resolved.IsValid());
            if (portal->GetRequireInteract()) {
                foundRequireInteractPortal = true;
                EXPECT_NE(object->GetComponent<Spark::InteractableComponent>(), nullptr);
                EXPECT_NE(object->GetComponent<Spark::Usable3DComponent>(), nullptr);
                foundDoorUsable = true;
            }
        }
        if (const auto* presentation = object->GetComponent<Spark::LevelPresentationComponent>()) {
            foundPresentation = true;
            EXPECT_EQ(presentation->GetLightingProfile(), Spark::SceneLightingProfile::Outdoor);
        }
        if (const auto* encounter = object->GetComponent<Spark::EncounterMarkerComponent>()) {
            foundEncounter = true;
            EXPECT_STREQ(encounter->GetEncounterId().CStr(), "Sentry");
        }
        if (object->GetComponent<Spark::AmmoGrant3DComponent>() != nullptr) {
            foundAmmo = true;
        }
        if (const auto* objective = object->GetComponent<Spark::ObjectiveMarkerComponent>()) {
            foundObjective = true;
            EXPECT_STREQ(objective->GetObjectiveId().CStr(), "reach_bunker");
        }
    });
    EXPECT_TRUE(foundPortal);
    EXPECT_TRUE(foundRequireInteractPortal);
    EXPECT_TRUE(foundDoorUsable);
    EXPECT_TRUE(foundPresentation);
    EXPECT_TRUE(foundEncounter);
    EXPECT_TRUE(foundAmmo);
    EXPECT_TRUE(foundObjective);

    Spark::LevelTransitionSpec spec = Spark::LevelTransitionSpec::FromSceneAssetPath(
            Spark::Utf8String("scenes/fps_outdoor.sparkscene"));
    Spark::LevelMapRuntime{}.ApplyPresentationFromMap(world, id, spec);
    EXPECT_EQ(spec.lightingProfile, Spark::SceneLightingProfile::Outdoor);
    EXPECT_TRUE(spec.enableIbl);
}