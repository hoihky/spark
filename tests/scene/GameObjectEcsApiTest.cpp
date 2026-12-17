#include <gtest/gtest.h>

#include "spark/ecs/GameComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/GameObjectQuery.hpp"
#include "spark/engine/FrameTiming.hpp"
#include "spark/engine/IEngineContext.hpp"
#include "spark/scene/core/EntityHandle.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace {

class NoOpEngineContext final : public Spark::IEngineContext {
public:
    Spark::Window& GetWindow() override { std::terminate(); }
    Spark::IFramePresenter& GetFramePresenter() override { std::terminate(); }
    Spark::IInput& GetInput() override { std::terminate(); }
    void GetFramebufferSize(int& outWidth, int& outHeight) const override {
        outWidth = 1280;
        outHeight = 720;
    }
    void SetSceneRenderParams(const Spark::SceneRenderParams& /*params*/) override {}
    Spark::SoundEngine* TryGetSoundEngine() noexcept override { return nullptr; }
    Spark::Scene* TryGetScene() noexcept override { return nullptr; }
    Spark::IImGuiLayer* TryGetImGuiLayer() noexcept override { return nullptr; }
};

struct TickCounter final : public Spark::GameComponent {
    static constexpr Spark::ComponentKind TypeKind = Spark::ComponentKind::TimeOfDayDriver;

    Spark::ComponentKind Kind() const noexcept override { return TypeKind; }

    int ticks = 0;

    void OnUpdate(const Spark::FrameTiming&, Spark::GameObject&, Spark::IEngineContext&) override { ++ticks; }
};

NoOpEngineContext gTestEngineContext{};

}  // namespace

TEST(GameObjectEcsApiTest, SetEnabledSkipsUpdateAndActiveIteration) {
    Spark::GameWorld world;
    Spark::GameObject* root = world.Entities().Create();
    Spark::GameObject* child = world.Entities().Create();
    ASSERT_TRUE(world.Entities().SetParent(child, root));

    auto* rootTick = root->AddComponent<TickCounter>();
    auto* childTick = child->AddComponent<TickCounter>();

    Spark::FrameTiming timing{};
    world.UpdateGameObjects(timing, gTestEngineContext);
    EXPECT_EQ(rootTick->ticks, 1);
    EXPECT_EQ(childTick->ticks, 1);

    root->SetEnabled(false);
    EXPECT_FALSE(root->IsEnabled());
    EXPECT_FALSE(root->IsEnabledInHierarchy());
    EXPECT_FALSE(child->IsEnabledInHierarchy());
    EXPECT_TRUE(child->IsEnabled());

    int activeVisited = 0;
    world.Entities().ForEachActive([&](Spark::GameObject*) { ++activeVisited; });
    EXPECT_EQ(activeVisited, 0);

    int inactiveVisited = 0;
    world.Entities().ForEach(
            [&](Spark::GameObject*) { ++inactiveVisited; }, Spark::QueryFilter::IncludeInactive());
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
    Spark::GameWorld world;
    Spark::GameObject* object = world.Entities().Create();
    object->SetActive(false);
    EXPECT_FALSE(object->IsEnabled());
    EXPECT_FALSE(object->IsActiveSelf());
    EXPECT_FALSE(object->IsActiveInHierarchy());
    object->SetEnabled(true);
    EXPECT_TRUE(object->IsActiveSelf());
}

TEST(GameObjectEcsApiTest, EntityHandleResolvesAndRejectsStale) {
    Spark::GameWorld world;
    Spark::GameObject* object = world.Entities().Create();
    const Spark::EntityHandle handle = object->GetHandle();
    EXPECT_TRUE(handle);
    EXPECT_FALSE(handle.IsNull());
    EXPECT_EQ(handle.GetId(), object->GetEntityId());
    EXPECT_EQ(handle.GetGeneration(), object->GetGeneration());

    EXPECT_EQ(world.TryResolve(handle), object);
    EXPECT_TRUE(world.IsGameObjectAlive(handle));
    EXPECT_EQ(world.Entities().TryResolve(handle), object);
    EXPECT_TRUE(world.Entities().IsAlive(handle));

    const Spark::EntityHandle wrongGeneration{handle.GetId(), handle.GetGeneration() + 1};
    EXPECT_EQ(world.TryResolve(wrongGeneration), nullptr);
    EXPECT_FALSE(world.IsGameObjectAlive(wrongGeneration));

    world.DestroyGameObjectImmediate(object);
    EXPECT_EQ(world.TryResolve(handle), nullptr);
    EXPECT_FALSE(world.IsGameObjectAlive(handle));
    EXPECT_EQ(world.TryGetGameObject(handle.GetId()), nullptr);
}

TEST(GameObjectEcsApiTest, EntityHandleNullAndPendingDestroy) {
    EXPECT_TRUE(Spark::EntityHandle::Null().IsNull());
    EXPECT_FALSE(static_cast<bool>(Spark::EntityHandle{}));

    Spark::GameWorld world;
    Spark::GameObject* object = world.Entities().Create();
    const Spark::EntityHandle handle = object->GetHandle();
    world.DestroyGameObjectAtEndOfFrame(object);
    EXPECT_FALSE(world.IsGameObjectAlive(object));
    EXPECT_FALSE(world.IsGameObjectAlive(handle));
    EXPECT_EQ(world.TryResolve(handle), nullptr);

    world.FlushPendingDestroyGameObjects();
    EXPECT_EQ(world.TryResolve(handle), nullptr);
}

TEST(GameObjectEcsApiTest, DistinctObjectsGetDistinctHandles) {
    Spark::GameWorld world;
    Spark::GameObject* a = world.Entities().Create();
    Spark::GameObject* b = world.Entities().Create();
    EXPECT_NE(a->GetHandle(), b->GetHandle());
    EXPECT_NE(a->GetEntityId(), b->GetEntityId());
}
