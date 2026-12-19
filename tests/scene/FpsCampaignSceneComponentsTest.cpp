#include "afire/ecs/components/gameplay/AmmoGrant3DComponent.hpp"
#include "afire/ecs/components/gameplay/InteractableComponent.hpp"
#include "afire/ecs/components/gameplay/Usable3DComponent.hpp"
#include "afire/ecs/components/world/EncounterMarkerComponent.hpp"
#include "afire/ecs/components/world/LevelPortalComponent.hpp"
#include "afire/ecs/components/world/LevelPresentationComponent.hpp"
#include "afire/ecs/components/world/ObjectiveMarkerComponent.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/scene/assets/ScenePathResolver.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/load/SceneManager.hpp"
#include "afire/scene/level/LevelMapRuntime.hpp"
#include "afire/scene/level/LevelPortal.hpp"
#include "afire/scene/level/LevelTransitionSpec.hpp"

#include <gtest/gtest.h>

TEST(FpsCampaignSceneComponentsTest, OutdoorSceneLoadsAuthoredComponents) {
    Afire::GameWorld world{};
    Afire::SceneManager scenes{world};
    const Afire::Utf8String path =
            Afire::ScenePathResolver::ResolveReadablePath("scenes/fps_outdoor.afirescene");
    ASSERT_FALSE(path.IsEmpty());

    Afire::SceneLoadOptions options{};
    options.assetsRoot = Afire::ScenePathResolver::AssetsRoot();
    const Afire::SceneInstanceId id = scenes.LoadSceneFromFile(path.CStr(), options);
    ASSERT_NE(id, Afire::kInvalidSceneInstanceId);

    bool foundPortal = false;
    bool foundRequireInteractPortal = false;
    bool foundPresentation = false;
    bool foundEncounter = false;
    bool foundAmmo = false;
    bool foundObjective = false;
    bool foundDoorUsable = false;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != id) {
            return;
        }
        if (const auto* portal = object->GetComponent<Afire::LevelPortalComponent>()) {
            foundPortal = true;
            const Afire::LevelPortal resolved = Afire::LevelPortal::TryResolve(*object);
            EXPECT_TRUE(resolved.IsValid());
            if (portal->GetRequireInteract()) {
                foundRequireInteractPortal = true;
                EXPECT_NE(object->GetComponent<Afire::InteractableComponent>(), nullptr);
                EXPECT_NE(object->GetComponent<Afire::Usable3DComponent>(), nullptr);
                foundDoorUsable = true;
            }
        }
        if (const auto* presentation = object->GetComponent<Afire::LevelPresentationComponent>()) {
            foundPresentation = true;
            EXPECT_EQ(presentation->GetLightingProfile(), Afire::SceneLightingProfile::Outdoor);
        }
        if (const auto* encounter = object->GetComponent<Afire::EncounterMarkerComponent>()) {
            foundEncounter = true;
            EXPECT_STREQ(encounter->GetEncounterId().CStr(), "Sentry");
        }
        if (object->GetComponent<Afire::AmmoGrant3DComponent>() != nullptr) {
            foundAmmo = true;
        }
        if (const auto* objective = object->GetComponent<Afire::ObjectiveMarkerComponent>()) {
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

    Afire::LevelTransitionSpec spec = Afire::LevelTransitionSpec::FromSceneAssetPath(
            Afire::Utf8String("scenes/fps_outdoor.afirescene"));
    Afire::LevelMapRuntime{}.ApplyPresentationFromMap(world, id, spec);
    EXPECT_EQ(spec.lightingProfile, Afire::SceneLightingProfile::Outdoor);
    EXPECT_TRUE(spec.enableIbl);
}