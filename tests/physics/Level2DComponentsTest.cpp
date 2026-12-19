#include <gtest/gtest.h>

#include <cmath>
#include <exception>

#include "afire/ecs/components/camera/Camera2DRigComponent.hpp"
#include "afire/ecs/components/camera/CameraBounds2DComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/gameplay/DamageZone2DComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/physics/2d/Hurtbox2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/ecs/components/world/SpawnPoint2DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/gameplay/CameraBounds2DResolve.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/physics/2d/PhysicsQueries2D.hpp"
#include "afire/scene/core/spawn/SceneSpawn2D.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace {

class NoOpEngineContext final : public Afire::IEngineContext {
public:
    Afire::Window& GetWindow() override { std::terminate(); }
    Afire::IFramePresenter& GetFramePresenter() override { std::terminate(); }
    Afire::IInput& GetInput() override { std::terminate(); }
    void GetFramebufferSize(int& outWidth, int& outHeight) const override {
        outWidth = 1280;
        outHeight = 720;
    }
    void SetSceneRenderParams(const Afire::SceneRenderParams& /*params*/) override {}
    Afire::SoundEngine* TryGetSoundEngine() noexcept override { return nullptr; }
    Afire::Scene* TryGetScene() noexcept override { return nullptr; }
    Afire::IImGuiLayer* TryGetImGuiLayer() noexcept override { return nullptr; }
};

}  // namespace

TEST(Level2DComponents, SpawnPoint2DResolvesFacingFromTransform) {
    Afire::GameWorld world{};
    Afire::GameObject* spawn = world.CreateGameObject();
    auto* tr = spawn->AddComponent<Afire::TransformComponent>();
    tr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitZ, 1.5707963F));
    auto* marker = spawn->AddComponent<Afire::SpawnPoint2DComponent>();
    marker->SetSpawnName("Checkpoint");
    marker->SetUseTransformFacing(true);

    const Afire::SceneSpawnPose2D pose = Afire::FindSpawnPoint2D(world, "Checkpoint");
    EXPECT_TRUE(pose.found);
    EXPECT_NEAR(pose.facingRadians, 1.5707963F, 0.001F);
}

TEST(Level2DComponents, CameraBounds2DSelectsContainingVolume) {
    Afire::GameWorld world{};
    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>()->SetTranslation({4.0F, 2.0F, 0.0F});

    Afire::GameObject* zone = world.CreateGameObject();
    zone->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 0.0F, 0.0F});
    auto* bounds = zone->AddComponent<Afire::CameraBounds2DComponent>();
    bounds->SetHalfExtents({8.0F, 6.0F});
    bounds->SetPriority(2);

    Afire::Vector2 minOut{};
    Afire::Vector2 maxOut{};
    EXPECT_TRUE(Afire::TryResolveCameraBounds2DForTarget(world, *player, minOut, maxOut));
    EXPECT_NEAR(minOut.x, -8.0F, 0.001F);
    EXPECT_NEAR(maxOut.x, 8.0F, 0.001F);
    EXPECT_NEAR(minOut.y, -6.0F, 0.001F);
    EXPECT_NEAR(maxOut.y, 6.0F, 0.001F);
}

TEST(Level2DComponents, DamageZone2DAppliesContinuousDamage) {
    Afire::GameWorld world{};
    constexpr std::uint16_t kHurtLayer = 1u << 6;

    Afire::GameObject* victim = world.CreateGameObject();
    victim->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 0.0F, 0.0F});
    victim->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Static, 0.0F);
    auto* hurtbox = victim->AddComponent<Afire::Hurtbox2DComponent>();
    hurtbox->SetRadius(0.5F);
    hurtbox->SetCategoryBits(kHurtLayer);
    auto* health = victim->AddComponent<Afire::HealthComponent>(10.0F);

    Afire::GameObject* hazard = world.CreateGameObject();
    hazard->AddComponent<Afire::TransformComponent>();
    auto* zone = hazard->AddComponent<Afire::DamageZone2DComponent>();
    zone->SetHalfExtents({3.0F, 3.0F});
    zone->SetDamagePerSecond(20.0F);
    Afire::PhysicsQueryFilter2D filter{};
    filter.queryCategoryBits = 1u << 2;
    filter.queryMaskBits = kHurtLayer;
    filter.hitSolids = false;
    filter.hitTriggers = true;
    zone->SetTargetFilter(filter);

    NoOpEngineContext context{};
    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.5F;
    zone->OnUpdate(timing, *hazard, context);

    EXPECT_LT(health->GetCurrent(), 10.0F);
}
