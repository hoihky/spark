#include <gtest/gtest.h>

#include <exception>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/physics/2d/CircleCollider2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Hurtbox2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Projectile2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/gameplay/Combat2D.hpp"
#include "afire/physics/2d/PhysicsQueries2D.hpp"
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

NoOpEngineContext gTestEngineContext{};

}  // namespace

TEST(Combat2DComponents, HurtboxInvulnerabilityBlocksDamage) {
    Afire::GameWorld world{};
    Afire::GameObject* victim = world.CreateGameObject();
    victim->AddComponent<Afire::HealthComponent>(10.0F);
    auto* hurtbox = victim->AddComponent<Afire::Hurtbox2DComponent>();
    hurtbox->SetInvulnerabilitySeconds(0.5F);
    hurtbox->NotifyDamageReceived();

    EXPECT_TRUE(hurtbox->IsInvulnerable());
    const float blocked = Afire::Combat2DTarget{*victim}.ApplyDamage(nullptr, 3.0F);
    EXPECT_FLOAT_EQ(blocked, 0.0F);

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.6F;
    hurtbox->OnUpdate(timing, *victim, gTestEngineContext);

    EXPECT_FALSE(hurtbox->IsInvulnerable());
    const float applied = Afire::Combat2DTarget{*victim}.ApplyDamage(nullptr, 3.0F);
    EXPECT_GT(applied, 0.0F);
}

TEST(Combat2DComponents, HurtboxSyncsTriggerCollider) {
    Afire::GameWorld world{};
    Afire::GameObject* target = world.CreateGameObject();
    auto* hurtbox = target->AddComponent<Afire::Hurtbox2DComponent>();
    hurtbox->SetRadius(0.42F);
    hurtbox->SetCategoryBits(1u << 4);

    Afire::CircleCollider2DComponent* circle = target->GetComponent<Afire::CircleCollider2DComponent>();
    ASSERT_NE(circle, nullptr);
    EXPECT_TRUE(circle->GetIsTrigger());
    EXPECT_FLOAT_EQ(circle->GetRadius(), 0.42F);
    EXPECT_EQ(circle->GetCategoryBits(), 1u << 4);
}

TEST(Combat2DComponents, ProjectileDamagesHurtboxTarget) {
    Afire::GameWorld world{};
    constexpr std::uint16_t kHurtLayer = 1u << 4;

    Afire::GameObject* enemy = world.CreateGameObject();
    enemy->AddComponent<Afire::TransformComponent>()->SetTranslation({2.5F, 0.0F, 0.0F});
    enemy->AddComponent<Afire::Rigidbody2DComponent>(Afire::RigidbodyBodyType2D::Static, 0.0F);
    auto* hurtbox = enemy->AddComponent<Afire::Hurtbox2DComponent>();
    hurtbox->SetRadius(0.6F);
    hurtbox->SetCategoryBits(kHurtLayer);
    auto* health = enemy->AddComponent<Afire::HealthComponent>(5.0F);

    Afire::GameObject* shooter = world.CreateGameObject();
    Afire::GameObject* bullet = world.CreateGameObject();
    bullet->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 0.0F, 0.0F});
    auto* projectile = bullet->AddComponent<Afire::Projectile2DComponent>();
    projectile->SetRadius(0.2F);
    projectile->SetDamage(2.0F);
    projectile->SetBlockOnSolidHit(false);
    projectile->SetDestroyOwnerOnDeactivate(false);
    Afire::PhysicsQueryFilter2D filter{};
    filter.queryCategoryBits = 1u << 3;
    filter.queryMaskBits = kHurtLayer;
    filter.hitSolids = false;
    filter.hitTriggers = true;
    projectile->SetTargetFilter(filter);
    projectile->Activate({0.0F, 0.0F}, {30.0F, 0.0F}, shooter);

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.1F;
    projectile->OnUpdate(timing, *bullet, gTestEngineContext);

    EXPECT_LT(health->GetCurrent(), 5.0F);
    EXPECT_FALSE(projectile->IsActive());
}
