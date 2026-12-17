#include <gtest/gtest.h>

#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/GameObjectQuery.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/rendering/BillboardComponent.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/LayerMask.hpp"
#include "spark/scene/core/Scene.hpp"
#include "spark/scene/core/SceneEntityRef.hpp"
#include "spark/scene/core/load/SceneManager.hpp"
#include "spark/scene/prefab/PrefabOverrideMap.hpp"
#include "spark/scene/serialization/SceneDocument.hpp"

namespace {

[[nodiscard]] Spark::SceneDocument MakeNamedEmptyScene(const char* name) {
    Spark::SceneDocument document{};
    document.header.name = Spark::Utf8String(name);
    Spark::EntityRecord entity{};
    entity.id = 1;
    entity.name = Spark::Utf8String("Root");
    document.entities.PushBack(entity);
    return document;
}

}  // namespace

TEST(GameWorldEcsApiP1Test, LayerMaskQueryAndSceneHelpers) {
    Spark::Scene scene;
    Spark::GameWorld& world = scene.GetWorld();

    Spark::GameObject* player = world.Entities().Create();
    player->SetTag("player");
    player->SetLayer(1);

    Spark::GameObject* enemy = world.Entities().Create();
    enemy->SetTag("enemy");
    enemy->SetLayer(2);

    Spark::GameObject* prop = world.Entities().Create();
    prop->SetLayer(3);

    EXPECT_TRUE(player->IsOnLayerMask(Spark::LayerMask::FromLayer(1)));
    EXPECT_FALSE(player->IsOnLayerMask(Spark::LayerMask::FromLayer(2)));

    Spark::Array<Spark::GameObject*> layerTwo;
    EXPECT_EQ(world.QueryObjects().CollectWithLayer(2, layerTwo), 1u);
    EXPECT_EQ(layerTwo[0], enemy);

    Spark::LayerMask combat = Spark::LayerMask::FromLayer(1) | Spark::LayerMask::FromLayer(2);
    Spark::Array<Spark::GameObject*> combatObjects;
    EXPECT_EQ(scene.CollectWithLayerMask(combat, combatObjects), 2u);
    EXPECT_EQ(scene.FindWithTag("player"), player);
    EXPECT_EQ(scene.FindWithLayer(3), prop);

    int visited = 0;
    world.Entities().ForEach(
            [&](Spark::GameObject*) { ++visited; }, Spark::QueryFilter::WithLayerMask(combat));
    EXPECT_EQ(visited, 2);
}

TEST(GameWorldEcsApiP1Test, EntityComponentViewIteratesMatchingArchetype) {
    Spark::GameWorld world;
    Spark::GameObject* withBoth = world.Entities().Create();
    withBoth->AddComponent<Spark::TransformComponent>();
    withBoth->AddComponent<Spark::BillboardComponent>();

    Spark::GameObject* transformOnly = world.Entities().Create();
    transformOnly->AddComponent<Spark::TransformComponent>();

    int matches = 0;
    world.Entities().View<Spark::TransformComponent, Spark::BillboardComponent>().Each(
            [&](Spark::GameObject* object, Spark::TransformComponent&, Spark::BillboardComponent&) {
                ++matches;
                EXPECT_EQ(object, withBoth);
            });
    EXPECT_EQ(matches, 1);

    int objects = 0;
    world.Entities().View<Spark::TransformComponent>().EachObject([&](Spark::GameObject*) { ++objects; });
    EXPECT_EQ(objects, 2);
}

TEST(GameWorldEcsApiP1Test, SceneEntityRefValidatesExpectedScene) {
    Spark::GameWorld world;
    Spark::GameObject* persistent = world.Entities().Create();
    persistent->MarkPersistent();
    EXPECT_TRUE(persistent->IsPersistent());

    Spark::GameObject* levelObject = world.Entities().Create();
    levelObject->SetSceneInstanceId(7);

    const Spark::SceneEntityRef levelRef = Spark::SceneEntityRef::FromObject(*levelObject);
    EXPECT_EQ(world.TryResolve(levelRef.GetHandle()), levelObject);
    EXPECT_EQ(levelRef.TryResolve(world), levelObject);

    const Spark::SceneEntityRef wrongScene{levelObject->GetHandle(), 99};
    EXPECT_EQ(wrongScene.TryResolve(world), nullptr);

    const Spark::SceneEntityRef persistentFromLevel{persistent->GetHandle(), 7};
    EXPECT_EQ(persistentFromLevel.TryResolve(world), persistent);

    world.DestroyGameObjectImmediate(levelObject);
    EXPECT_EQ(levelRef.TryResolve(world), nullptr);
}

TEST(GameWorldEcsApiP1Test, PrefabOverrideMapAppliesByNameAndRoots) {
    Spark::GameWorld world;
    const Spark::SceneInstanceId instanceId = 42;

    Spark::GameObject* root = world.Entities().Create();
    root->SetSceneInstanceId(instanceId);
    root->GetName() = Spark::Utf8String("Root");
    root->AddComponent<Spark::TransformComponent>();

    Spark::GameObject* child = world.Entities().Create();
    child->SetSceneInstanceId(instanceId);
    child->GetName() = Spark::Utf8String("Turret");
    ASSERT_TRUE(world.Entities().SetParent(child, root));

    Spark::PrefabOverrideMap overrides;
    overrides.Object("").SetLocalPosition(Spark::Vector3{10.0F, 0.0F, 0.0F});
    overrides.Object("Turret").SetTag("enemy").SetLayer(4).SetEnabled(false);
    overrides.Apply(world, instanceId);

    EXPECT_FLOAT_EQ(root->GetComponent<Spark::TransformComponent>()->GetLocalTransform().translation.x, 10.0F);
    EXPECT_EQ(child->GetTag(), Spark::Utf8String("enemy"));
    EXPECT_EQ(child->GetLayer(), 4u);
    EXPECT_FALSE(child->IsEnabled());
}

TEST(GameWorldEcsApiP1Test, SceneManagerNamedRegistry) {
    Spark::GameWorld world;
    Spark::SceneManager scenes{world};

    const Spark::SceneDocument hub = MakeNamedEmptyScene("Hub");
    const Spark::SceneDocument arena = MakeNamedEmptyScene("Arena");

    Spark::SceneLoadOptions hubOpts{};
    hubOpts.sceneName = Spark::Utf8String("Hub");
    hubOpts.additive = true;
    const Spark::SceneInstanceId hubId = scenes.BeginLoadSceneAsync(hub, "memory://hub", hubOpts);
    ASSERT_NE(hubId, Spark::kInvalidSceneInstanceId);

    Spark::SceneLoadOptions arenaOpts{};
    arenaOpts.sceneName = Spark::Utf8String("Arena");
    arenaOpts.additive = true;
    const Spark::SceneInstanceId arenaId = scenes.BeginLoadSceneAsync(arena, "memory://arena", arenaOpts);
    ASSERT_NE(arenaId, Spark::kInvalidSceneInstanceId);

    EXPECT_EQ(scenes.FindSceneByName("Hub"), hubId);
    EXPECT_EQ(scenes.FindSceneByName("Arena"), arenaId);
    EXPECT_EQ(scenes.FindSceneByName("Missing"), Spark::kInvalidSceneInstanceId);

    ASSERT_NE(scenes.TryGetSceneName(hubId), nullptr);
    EXPECT_EQ(*scenes.TryGetSceneName(hubId), Spark::Utf8String("Hub"));
    ASSERT_NE(scenes.TryGetScenePath(arenaId), nullptr);
    EXPECT_EQ(*scenes.TryGetScenePath(arenaId), Spark::Utf8String("memory://arena"));

    Spark::Array<Spark::SceneInstanceId> loaded;
    scenes.CollectLoadedScenes(loaded);
    EXPECT_EQ(loaded.GetSize(), 2u);

    Spark::Array<Spark::GameObject*> roots;
    EXPECT_GE(scenes.CollectSceneRoots(hubId, roots), 1u);
}
