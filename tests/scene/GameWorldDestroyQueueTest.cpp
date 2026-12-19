#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/scene/core/EntityId.hpp"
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

struct DestroyOnUpdate final : public Afire::GameComponent {
    static constexpr Afire::ComponentKind TypeKind = Afire::ComponentKind::TimeOfDayDriver;

    Afire::ComponentKind Kind() const noexcept override { return TypeKind; }

    Afire::GameObject* target = nullptr;

    void OnUpdate(const Afire::FrameTiming&, Afire::GameObject&, Afire::IEngineContext&) override {
        if (target != nullptr) {
            target->GetWorld().DestroyGameObject(target);
        }
    }
};

NoOpEngineContext gTestEngineContext{};

}  // namespace

TEST(GameWorldDestroyQueueTest, DestroyDuringUpdateIsDeferredUntilFlush) {
    Afire::GameWorld world;
    Afire::GameObject* victim = world.CreateGameObject();
    const Afire::EntityId victimId = victim->GetEntityId();
    victim->AddComponent<Afire::TransformComponent>();

    Afire::GameObject* runner = world.CreateGameObject();
    auto* destroyer = runner->AddComponent<DestroyOnUpdate>();
    destroyer->target = victim;

    EXPECT_EQ(world.GetGameObjectCount(), 2u);
    EXPECT_TRUE(world.IsGameObjectAlive(victim));

    Afire::FrameTiming timing{};
    world.UpdateGameObjects(timing, gTestEngineContext);

    EXPECT_EQ(world.GetGameObjectCount(), 1u);
    EXPECT_TRUE(world.IsGameObjectAlive(runner));
    EXPECT_EQ(world.TryGetGameObject(victimId), nullptr);
}

TEST(GameWorldDestroyQueueTest, TryGetGameObjectByEntityId) {
    Afire::GameWorld world;
    Afire::GameObject* object = world.CreateGameObject();
    const Afire::EntityId id = object->GetEntityId();
    EXPECT_EQ(world.TryGetGameObject(id), object);
    world.DestroyGameObjectImmediate(object);
    EXPECT_EQ(world.TryGetGameObject(id), nullptr);
}

TEST(GameWorldDestroyQueueTest, IsGameObjectAliveRespectsPendingDestroy) {
    Afire::GameWorld world;
    Afire::GameObject* object = world.CreateGameObject();
    EXPECT_TRUE(world.IsGameObjectAlive(object));
    world.DestroyGameObjectAtEndOfFrame(object);
    EXPECT_FALSE(world.IsGameObjectAlive(object));
    EXPECT_NE(object, nullptr);
    EXPECT_EQ(world.GetGameObjectCount(), 1u);
    world.FlushPendingDestroyGameObjects();
    EXPECT_EQ(world.TryGetGameObject(object->GetEntityId()), nullptr);
}

TEST(GameWorldDestroyQueueTest, DestroyAtEndOfFrameDoesNotFlushImmediately) {
    Afire::GameWorld world;
    Afire::GameObject* a = world.CreateGameObject();
    Afire::GameObject* b = world.CreateGameObject();

    world.DestroyGameObjectAtEndOfFrame(a);
    world.DestroyGameObjectAtEndOfFrame(b);

    EXPECT_FALSE(world.IsGameObjectAlive(a));
    EXPECT_FALSE(world.IsGameObjectAlive(b));
    EXPECT_EQ(world.GetGameObjectCount(), 2u);

    world.FlushPendingDestroyGameObjects();
    EXPECT_EQ(world.GetGameObjectCount(), 0u);
}

TEST(GameWorldDestroyQueueTest, DestroyDuringDeferredScopeIsQueuedUntilFlush) {
    Afire::GameWorld world;
    Afire::GameObject* victim = world.CreateGameObject();
    const Afire::EntityId victimId = victim->GetEntityId();

    EXPECT_FALSE(world.DefersDestroyGameObjects());
    world.BeginDeferredDestroyScope();
    EXPECT_TRUE(world.DefersDestroyGameObjects());

    world.DestroyGameObject(victim);
    EXPECT_FALSE(world.IsGameObjectAlive(victim));
    EXPECT_NE(world.TryGetGameObject(victimId), nullptr);
    EXPECT_EQ(world.GetGameObjectCount(), 1u);

    world.EndDeferredDestroyScope();
    EXPECT_FALSE(world.DefersDestroyGameObjects());
    EXPECT_EQ(world.GetGameObjectCount(), 1u);

    world.FlushPendingDestroyGameObjects();
    EXPECT_EQ(world.TryGetGameObject(victimId), nullptr);
    EXPECT_EQ(world.GetGameObjectCount(), 0u);
}

TEST(GameWorldDestroyQueueTest, EndOfFrameDestroyDuringSubsystemScopeStaysUntilFlush) {
    Afire::GameWorld world;
    Afire::GameObject* victim = world.CreateGameObject();
    const Afire::EntityId victimId = victim->GetEntityId();

    world.BeginDeferredDestroyScope();
    world.DestroyGameObjectAtEndOfFrame(victim);
    world.EndDeferredDestroyScope();

    EXPECT_FALSE(world.IsGameObjectAlive(victim));
    EXPECT_NE(world.TryGetGameObject(victimId), nullptr);
    EXPECT_EQ(world.GetGameObjectCount(), 1u);

    world.FlushPendingDestroyGameObjects();
    EXPECT_EQ(world.TryGetGameObject(victimId), nullptr);
}

TEST(GameWorldDestroyQueueTest, NestedDeferredDestroyScopesDeferUntilOuterFlush) {
    Afire::GameWorld world;
    Afire::GameObject* victim = world.CreateGameObject();
    const Afire::EntityId victimId = victim->GetEntityId();

    world.BeginDeferredDestroyScope();
    world.BeginDeferredDestroyScope();
    world.DestroyGameObject(victim);
    world.EndDeferredDestroyScope();
    EXPECT_EQ(world.GetGameObjectCount(), 1u);

    world.EndDeferredDestroyScope();
    EXPECT_EQ(world.GetGameObjectCount(), 1u);

    world.FlushPendingDestroyGameObjects();
    EXPECT_EQ(world.TryGetGameObject(victimId), nullptr);
}