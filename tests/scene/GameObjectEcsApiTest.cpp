#include <gtest/gtest.h>

#include "afire/ecs/GameComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/GameObjectQuery.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/scene/core/EntityHandle.hpp"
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

struct TickCounter final : public Afire::GameComponent {
    static constexpr Afire::ComponentKind TypeKind = Afire::ComponentKind::TimeOfDayDriver;

    Afire::ComponentKind Kind() const noexcept override { return TypeKind; }

    int ticks = 0;

    void OnUpdate(const Afire::FrameTiming&, Afire::GameObject&, Afire::IEngineContext&) override { ++ticks; }
};

NoOpEngineContext gTestEngineContext{};

}  // namespace

TEST(GameObjectEcsApiTest, SetEnabledSkipsUpdateAndActiveIteration) {
    Afire::GameWorld world;
    Afire::GameObject* root = world.Entities().Create();
    Afire::GameObject* child = world.Entities().Create();
    ASSERT_TRUE(world.Entities().SetParent(child, root));

    auto* rootTick = root->AddComponent<TickCounter>();
    auto* childTick = child->AddComponent<TickCounter>();

    Afire::FrameTiming timing{};
    world.UpdateGameObjects(timing, gTestEngineContext);
    EXPECT_EQ(rootTick->ticks, 1);
    EXPECT_EQ(childTick->ticks, 1);

    root->SetEnabled(false);
    EXPECT_FALSE(root->IsEnabled());
    EXPECT_FALSE(root->IsEnabledInHierarchy());
    EXPECT_FALSE(child->IsEnabledInHierarchy());
    EXPECT_TRUE(child->IsEnabled());

    int activeVisited = 0;
    world.Entities().ForEachActive([&](Afire::GameObject*) { ++activeVisited; });
    EXPECT_EQ(activeVisited, 0);

    int inactiveVisited = 0;
    world.Entities().ForEach(
            [&](Afire::GameObject*) { ++inactiveVisited; }, Afire::QueryFilter::IncludeInactive());
    EXPECT_EQ(inactiveVisited, 2);

    world.UpdateGameObjects(timing, gTestEngineContext);
    EXPECT_EQ(rootTick->ticks, 1);
    EXPECT_EQ(childTick->ticks, 1);

    root->SetEnabled(true);
    world.UpdateGameObjects(timing, gTestEngineContext);
    EXPECT_EQ(rootTick->ticks, 2);
    EXPECT_EQ(childTick->ticks, 2);
}

TEST(GameObjectEcsApiTest, SetActiveAliasesSetEnabled) {
    Afire::GameWorld world;
    Afire::GameObject* object = world.Entities().Create();
    object->SetActive(false);
    EXPECT_FALSE(object->IsEnabled());
    EXPECT_FALSE(object->IsActiveSelf());
    EXPECT_FALSE(object->IsActiveInHierarchy());
    object->SetEnabled(true);
    EXPECT_TRUE(object->IsActiveSelf());
}

TEST(GameObjectEcsApiTest, EntityHandleResolvesAndRejectsStale) {
    Afire::GameWorld world;
    Afire::GameObject* object = world.Entities().Create();
    const Afire::EntityHandle handle = object->GetHandle();
    EXPECT_TRUE(handle);
    EXPECT_FALSE(handle.IsNull());
    EXPECT_EQ(handle.GetId(), object->GetEntityId());
    EXPECT_EQ(handle.GetGeneration(), object->GetGeneration());

    EXPECT_EQ(world.TryResolve(handle), object);
    EXPECT_TRUE(world.IsGameObjectAlive(handle));
    EXPECT_EQ(world.Entities().TryResolve(handle), object);
    EXPECT_TRUE(world.Entities().IsAlive(handle));

    const Afire::EntityHandle wrongGeneration{handle.GetId(), handle.GetGeneration() + 1};
    EXPECT_EQ(world.TryResolve(wrongGeneration), nullptr);
    EXPECT_FALSE(world.IsGameObjectAlive(wrongGeneration));

    world.DestroyGameObjectImmediate(object);
    EXPECT_EQ(world.TryResolve(handle), nullptr);
    EXPECT_FALSE(world.IsGameObjectAlive(handle));
    EXPECT_EQ(world.TryGetGameObject(handle.GetId()), nullptr);
}

TEST(GameObjectEcsApiTest, EntityHandleNullAndPendingDestroy) {
    EXPECT_TRUE(Afire::EntityHandle::Null().IsNull());
    EXPECT_FALSE(static_cast<bool>(Afire::EntityHandle{}));

    Afire::GameWorld world;
    Afire::GameObject* object = world.Entities().Create();
    const Afire::EntityHandle handle = object->GetHandle();
    world.DestroyGameObjectAtEndOfFrame(object);
    EXPECT_FALSE(world.IsGameObjectAlive(object));
    EXPECT_FALSE(world.IsGameObjectAlive(handle));
    EXPECT_EQ(world.TryResolve(handle), nullptr);

    world.FlushPendingDestroyGameObjects();
    EXPECT_EQ(world.TryResolve(handle), nullptr);
}

TEST(GameObjectEcsApiTest, DistinctObjectsGetDistinctHandles) {
    Afire::GameWorld world;
    Afire::GameObject* a = world.Entities().Create();
    Afire::GameObject* b = world.Entities().Create();
    EXPECT_NE(a->GetHandle(), b->GetHandle());
    EXPECT_NE(a->GetEntityId(), b->GetEntityId());
}
