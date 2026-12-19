#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/ParticleEmitterComponent.hpp"
#include "afire/ecs/components/rendering/VfxPlayerComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/scene/assets/GameWorldAssetCache.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/vfx/VfxAsset.hpp"
#include "afire/scene/vfx/VfxAssetLoader.hpp"
#include "afire/scene/vfx/VfxEffectDefinition.hpp"

#include <cstdio>

namespace {

void RemoveIfExists(const char* path) {
    if (path != nullptr) {
        std::remove(path);
    }
}

}  // namespace

TEST(VfxCompositeTest, FireworksBuiltinIsComposite) {
    Afire::VfxAsset asset = Afire::VfxAsset::FromBuiltin("fireworks");
    EXPECT_TRUE(asset.IsComposite());
    EXPECT_EQ(asset.definition.emitters.GetSize(), 3u);
}

TEST(VfxCompositeTest, LoadsFireworksAssetFile) {
    Afire::GameWorldAssetCache cache{};
    const Afire::AssetLoadOutcome<Afire::VfxAsset> outcome =
            Afire::VfxAssetLoader::TryLoadFromFile("vfx/fireworks", cache);
    ASSERT_TRUE(outcome.ok);
    EXPECT_TRUE(outcome.value.IsComposite());
    EXPECT_EQ(outcome.value.definition.emitters.GetSize(), 3u);
    EXPECT_FLOAT_EQ(outcome.value.definition.emitters[1].startTimeSeconds, 0.28F);
    EXPECT_EQ(outcome.value.definition.emitters[1].burstCount, 96u);
}

TEST(VfxCompositeTest, PlayOnceSpawnsTrailImmediately) {
    Afire::GameWorld world{};
    Afire::GameObject* go = world.CreateGameObject();
    go->AddComponent<Afire::TransformComponent>();
    Afire::VfxPlayerComponent* player = go->AddComponent<Afire::VfxPlayerComponent>();
    player->SetVfxAssetKey("fireworks");
    player->PlayOnce(*go);

    bool trailActive = false;
    for (std::size_t i = 0; i < go->GetChildren().GetSize(); ++i) {
        Afire::GameObject* child = go->GetChildren()[i];
        if (const Afire::ParticleEmitterComponent* pe = child->GetComponent<Afire::ParticleEmitterComponent>()) {
            if (pe->IsEmitterEnabled() && pe->GetEmissionRate() > 0.0F) {
                trailActive = true;
            }
        }
    }
    EXPECT_TRUE(trailActive);
}

TEST(VfxCompositeTest, SavesAndReloadsCompositeAsset) {
    Afire::GameWorldAssetCache cache{};
    Afire::VfxAsset asset = Afire::VfxEffectDefinition::Fireworks().ToAsset();

    Afire::Utf8String diskPath(AFIRE_BUILD_ASSETS_DIR);
    diskPath.AppendUtf8("/vfx/test_composite.afirevfx");
    RemoveIfExists(diskPath.CStr());
    ASSERT_TRUE(Afire::VfxAssetLoader::TrySaveToFile(diskPath.CStr(), asset, AFIRE_BUILD_ASSETS_DIR));

    const Afire::AssetLoadOutcome<Afire::VfxAsset> loaded =
            Afire::VfxAssetLoader::TryLoadFromFile("vfx/test_composite", cache);
    ASSERT_TRUE(loaded.ok);
    EXPECT_TRUE(loaded.value.IsComposite());
    EXPECT_EQ(loaded.value.definition.emitters.GetSize(), 3u);
    RemoveIfExists(diskPath.CStr());
}

TEST(VfxCompositeTest, ConfettiBuiltinResolves) {
    Afire::VfxAsset asset{};
    Afire::GameWorld world{};
    ASSERT_TRUE(Afire::VfxAsset::TryResolve("confetti", world, asset));
    EXPECT_TRUE(asset.IsComposite());
    EXPECT_GE(asset.definition.emitters.GetSize(), 1u);
}

TEST(VfxCompositeTest, MeteorStrikeBuiltinResolves) {
    Afire::VfxAsset asset = Afire::VfxAsset::FromBuiltin("meteor_strike");
    EXPECT_TRUE(asset.IsComposite());
    EXPECT_EQ(asset.definition.emitters.GetSize(), 3u);
    EXPECT_FLOAT_EQ(asset.definition.emitters[1].startTimeSeconds, 0.36F);
}

TEST(VfxCompositeTest, MagicImpactBuiltinResolves) {
    Afire::VfxAsset asset = Afire::VfxAsset::FromBuiltin("magic_impact");
    EXPECT_TRUE(asset.IsComposite());
    EXPECT_EQ(asset.definition.emitters.GetSize(), 3u);
}

TEST(VfxCompositeTest, SmokeGrenadeLoadsFromDisk) {
    Afire::GameWorldAssetCache cache{};
    const Afire::AssetLoadOutcome<Afire::VfxAsset> outcome =
            Afire::VfxAssetLoader::TryLoadFromFile("vfx/smoke_grenade", cache);
    ASSERT_TRUE(outcome.ok);
    EXPECT_TRUE(outcome.value.IsComposite());
    EXPECT_EQ(outcome.value.definition.emitters.GetSize(), 2u);
}
