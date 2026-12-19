#include <cstdio>

#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/core/Array.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/ParticleEmitterComponent.hpp"
#include "afire/ecs/components/rendering/VfxPlayerComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/scene/assets/GameWorldAssetCache.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "afire/scene/serialization/IComponentSnapshotHandler.hpp"
#include "afire/scene/vfx/VfxAsset.hpp"
#include "afire/scene/vfx/VfxAssetLoader.hpp"
#include "afire/scene/vfx/VfxSubsystemProcess.hpp"

namespace {

void RemoveIfExists(const char* path) {
    if (path != nullptr) {
        std::remove(path);
    }
}

Afire::Utf8String TestVfxDiskPath() {
    Afire::Utf8String path(AFIRE_BUILD_ASSETS_DIR);
    path.AppendUtf8("/vfx/test_roundtrip.afirevfx");
    return path;
}

}  // namespace

TEST(VfxAssetLoaderTest, LoadsBuiltinExplosionAsset) {
    Afire::GameWorldAssetCache cache{};
    const Afire::AssetLoadOutcome<Afire::VfxAsset> outcome =
            Afire::VfxAssetLoader::TryLoadFromFile("vfx/explosion", cache);
    ASSERT_TRUE(outcome.ok);
    EXPECT_STREQ(outcome.value.builtinName.CStr(), "explosion");
    EXPECT_EQ(outcome.value.burstCount, 112u);
}

TEST(VfxAssetLoaderTest, SavesAndReloadsCustomAsset) {
    Afire::GameWorldAssetCache cache{};
    Afire::VfxAsset asset{};
    asset.emitter.maxParticles = 128;
    asset.emitter.emissionRate = 12.0F;
    asset.emitter.lifeMin = 0.2F;
    asset.emitter.lifeMax = 0.5F;
    asset.burstCount = 8;

    const Afire::Utf8String diskPath = TestVfxDiskPath();
    RemoveIfExists(diskPath.CStr());
    ASSERT_TRUE(Afire::VfxAssetLoader::TrySaveToFile(diskPath.CStr(), asset, AFIRE_BUILD_ASSETS_DIR));
    const Afire::AssetLoadOutcome<Afire::VfxAsset> loaded =
            Afire::VfxAssetLoader::TryLoadFromFile("vfx/test_roundtrip", cache);
    ASSERT_TRUE(loaded.ok);
    EXPECT_TRUE(loaded.value.builtinName.IsEmpty());
    EXPECT_EQ(loaded.value.burstCount, 8u);
    EXPECT_FLOAT_EQ(loaded.value.emitter.emissionRate, 12.0F);
    RemoveIfExists(diskPath.CStr());
}

TEST(VfxPlayerComponentTest, PlayOnceSpawnsBurstParticles) {
    Afire::GameWorld world{};
    Afire::GameObject* go = world.CreateGameObject();
    go->AddComponent<Afire::TransformComponent>();
    Afire::VfxPlayerComponent* player = go->AddComponent<Afire::VfxPlayerComponent>();
    player->SetVfxAssetKey("explosion");
    player->PlayOnce(*go);

    Afire::ParticleEmitterComponent* pe = go->GetComponent<Afire::ParticleEmitterComponent>();
    ASSERT_NE(pe, nullptr);
    EXPECT_GT(pe->GetAliveParticleCount(), 0u);
}

TEST(VfxPlayerComponentTest, SnapshotRoundTrip) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();
    Afire::VfxPlayerComponent* player = source->AddComponent<Afire::VfxPlayerComponent>();
    player->SetVfxAssetKey("vfx/impact");
    player->SetPlayOnStartOnce(true);

    const Afire::IComponentSnapshotHandler* handler =
            Afire::ComponentSnapshotRegistry::Default().Find(Afire::ComponentKind::VfxPlayer);
    ASSERT_NE(handler, nullptr);
    Afire::SceneCaptureContext captureCtx{};
    Afire::ComponentRecord captured{};
    ASSERT_TRUE(handler->TryCapture(*source, captureCtx, captured));

    Afire::SceneApplyContext applyCtx{};
    ASSERT_TRUE(handler->TryRestore(*restored, captured, world, applyCtx));

    const Afire::VfxPlayerComponent* restoredPlayer = restored->GetComponent<Afire::VfxPlayerComponent>();
    ASSERT_NE(restoredPlayer, nullptr);
    EXPECT_STREQ(restoredPlayer->GetVfxAssetKey().CStr(), "vfx/impact");
    EXPECT_TRUE(restoredPlayer->GetPlayOnStartOnce());
}

TEST(VfxAssetTest, PlayOnceLootSparkleBurstsWithoutContinuousEmission) {
    Afire::GameWorld world{};
    Afire::GameObject* go = world.CreateGameObject();
    go->AddComponent<Afire::TransformComponent>();
    Afire::ParticleEmitterComponent* pe = go->AddComponent<Afire::ParticleEmitterComponent>();

    Afire::VfxAsset asset = Afire::VfxAsset::FromBuiltin("loot_sparkle");
    EXPECT_GT(asset.burstCount, 0u);
    asset.Activate(*pe, *go, Afire::VfxPlaybackMode::Once);
    EXPECT_EQ(pe->GetEmissionRate(), 0.0F);
    EXPECT_GT(pe->GetAliveParticleCount(), 0u);
}

TEST(VfxSubsystemTest, QueuedOneShotCreatesParticles) {
    Afire::GameWorld world{};
    world.GetVfxSubsystem().Queue("explosion", {1.0F, 2.0F, 3.0F});
    Afire::ProcessVfx(world);

    Afire::Array<Afire::SceneParticleInstance> instances{};
    world.Entities().ForEachActive([&instances](Afire::GameObject* object) {
        if (object == nullptr) {
            return;
        }
        if (object->GetName() != Afire::Utf8String("__vfx_pooled")) {
            return;
        }
        if (const Afire::ParticleEmitterComponent* pe = object->GetComponent<Afire::ParticleEmitterComponent>()) {
            pe->CollectInstances(instances);
        }
    });
    EXPECT_GT(instances.GetSize(), 0u);
}
