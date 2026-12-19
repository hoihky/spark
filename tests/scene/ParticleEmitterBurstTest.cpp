#include <gtest/gtest.h>

#include "afire/core/Array.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/ParticleEmitterComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/vfx/VfxLibrary.hpp"

TEST(ParticleEmitterBurstTest, BurstSpawnsRequestedParticles) {
    Afire::GameWorld world{};
    Afire::GameObject* go = world.CreateGameObject();
    go->AddComponent<Afire::TransformComponent>();

    Afire::ParticleEmitterComponent* pe = go->AddComponent<Afire::ParticleEmitterComponent>();
    Afire::VfxLibrary::ApplyBuiltin(Afire::VfxBuiltinId::Explosion, *pe);
    pe->Burst(*go, 32);

    Afire::Array<Afire::SceneParticleInstance> instances{};
    pe->CollectInstances(instances);
    EXPECT_EQ(instances.GetSize(), 32u);
}

TEST(ParticleEmitterBurstTest, ExtendedBuiltinNamesResolve) {
    EXPECT_TRUE(Afire::VfxLibrary::IsBuiltinName("rain"));
    EXPECT_TRUE(Afire::VfxLibrary::IsBuiltinName("muzzle_flash"));
    EXPECT_TRUE(Afire::VfxLibrary::IsBuiltinName("heal"));
    EXPECT_TRUE(Afire::VfxLibrary::IsBuiltinName("loot_sparkle"));
    EXPECT_TRUE(Afire::VfxLibrary::IsBuiltinName("magic_bolt"));
    EXPECT_TRUE(Afire::VfxLibrary::IsBuiltinName("meteor_trail"));
    EXPECT_TRUE(Afire::VfxLibrary::IsBuiltinName("shockwave"));
    EXPECT_EQ(Afire::VfxLibrary::GetDefaultBurstCount(Afire::VfxBuiltinId::MuzzleFlash), 28u);
    EXPECT_EQ(Afire::VfxLibrary::GetDefaultBurstCount(Afire::VfxBuiltinId::Explosion), 112u);
}

TEST(ParticleEmitterBurstTest, BuiltinNamesResolve) {
    Afire::GameWorld world{};
    Afire::GameObject* go = world.CreateGameObject();
    Afire::ParticleEmitterComponent* pe = go->AddComponent<Afire::ParticleEmitterComponent>();

    EXPECT_TRUE(Afire::VfxLibrary::TryApplyBuiltinByName("explosion", *pe));
    EXPECT_FLOAT_EQ(pe->GetEmissionRate(), 0.0F);
    EXPECT_TRUE(pe->GetUseLocalEmission());
}
