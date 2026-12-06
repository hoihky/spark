#include "spark/ecs/components/world/EncounterMarkerComponent.hpp"
#include "spark/ecs/components/world/LevelPortalComponent.hpp"
#include "spark/ecs/components/world/LevelPresentationComponent.hpp"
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
    bool foundPresentation = false;
    bool foundEncounter = false;
    world.Entities().ForEach([&](Spark::GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != id) {
            return;
        }
        if (object->GetComponent<Spark::LevelPortalComponent>() != nullptr) {
            foundPortal = true;
            const Spark::LevelPortal portal = Spark::LevelPortal::TryResolve(*object);
            EXPECT_TRUE(portal.IsValid());
        }
        if (const auto* presentation = object->GetComponent<Spark::LevelPresentationComponent>()) {
            foundPresentation = true;
            EXPECT_EQ(presentation->GetLightingProfile(), Spark::SceneLightingProfile::Outdoor);
        }
        if (const auto* encounter = object->GetComponent<Spark::EncounterMarkerComponent>()) {
            foundEncounter = true;
            EXPECT_STREQ(encounter->GetEncounterId().CStr(), "Sentry");
        }
    });
    EXPECT_TRUE(foundPortal);
    EXPECT_TRUE(foundPresentation);
    EXPECT_TRUE(foundEncounter);

    Spark::LevelTransitionSpec spec = Spark::LevelTransitionSpec::FromSceneAssetPath(
            Spark::Utf8String("scenes/fps_outdoor.sparkscene"));
    Spark::LevelMapRuntime{}.ApplyPresentationFromMap(world, id, spec);
    EXPECT_EQ(spec.lightingProfile, Spark::SceneLightingProfile::Outdoor);
    EXPECT_TRUE(spec.enableIbl);
}