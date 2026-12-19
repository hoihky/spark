#include <gtest/gtest.h>

#include <exception>

#include "afire/ecs/components/gameplay/CombatHurtFlash3DComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/physics/3d/Hurtbox3DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/gameplay/Combat3D.hpp"
#include "afire/physics/3d/CollisionFilter3D.hpp"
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

TEST(Combat3DComponents, HurtboxInvulnerabilityBlocksDamage) {
    Afire::GameWorld world{};
    Afire::GameObject* victim = world.CreateGameObject();
    victim->AddComponent<Afire::HealthComponent>(10.0F);
    auto* hurtbox = victim->AddComponent<Afire::Hurtbox3DComponent>();
    hurtbox->SetInvulnerabilitySeconds(0.5F);
    hurtbox->NotifyDamageReceived();

    EXPECT_TRUE(hurtbox->IsInvulnerable());
    const float blocked = Afire::Combat3DTarget{*victim}.ApplyDamage(nullptr, 3.0F);
    EXPECT_FLOAT_EQ(blocked, 0.0F);

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.6F;
    hurtbox->OnUpdate(timing, *victim, gTestEngineContext);

    EXPECT_FALSE(hurtbox->IsInvulnerable());
    const float applied = Afire::Combat3DTarget{*victim}.ApplyDamage(nullptr, 3.0F);
    EXPECT_GT(applied, 0.0F);
}

TEST(Combat3DComponents, LayerFilteredHurtboxQueryFindsEnemy) {
    Afire::GameWorld world{};
    Afire::GameObject* enemy = world.CreateGameObject();
    auto* hurtbox = enemy->AddComponent<Afire::Hurtbox3DComponent>();
    hurtbox->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));
    hurtbox->SetMaskBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player));

    Afire::PhysicsQueryFilter3D filter{};
    filter.queryCategoryBits = Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Player);
    filter.queryMaskBits = Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy);

    Afire::CombatHurtboxSphereQuery query{world};
    query.SetFilter(filter);
    Afire::Array<Afire::CombatHurtboxOverlap> hits{};
    query.CollectOverlaps(hurtbox->GetWorldCenter(*enemy), 1.0F, hits);
    EXPECT_EQ(hits.GetSize(), 1u);
    EXPECT_EQ(hits[0].GetOwner(), enemy);
}

TEST(Combat3DComponents, HurtFlashTintsOnDamageAndRestores) {
    Afire::GameWorld world{};
    Afire::GameObject* dummy = world.CreateGameObject();
    auto* health = dummy->AddComponent<Afire::HealthComponent>(20.0F);
    auto* material = dummy->AddComponent<Afire::MaterialComponent>();
    material->SetTint(Afire::Vector3{0.5F, 0.5F, 0.5F});
    auto* flash = dummy->AddComponent<Afire::CombatHurtFlash3DComponent>();
    flash->SetFlashDuration(0.1F);
    flash->SetHurtTint(Afire::Vector3{1.0F, 0.0F, 0.0F});

    health->ApplyDamage(5.0F, nullptr);
    const Afire::Vector3 flashTint = material->GetTint();
    EXPECT_FLOAT_EQ(flashTint.x, 1.0F);
    EXPECT_FLOAT_EQ(flashTint.y, 0.0F);
    EXPECT_FLOAT_EQ(flashTint.z, 0.0F);

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 0.15F;
    flash->OnUpdate(timing, *dummy, gTestEngineContext);
    const Afire::Vector3 restored = material->GetTint();
    EXPECT_FLOAT_EQ(restored.x, 0.5F);
    EXPECT_FLOAT_EQ(restored.y, 0.5F);
    EXPECT_FLOAT_EQ(restored.z, 0.5F);
}
