#include <gtest/gtest.h>

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/GameObjectQuery.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/BillboardComponent.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/LayerMask.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/core/SceneEntityRef.hpp"
#include "afire/scene/core/load/SceneManager.hpp"
#include "afire/scene/prefab/PrefabOverrideMap.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"

namespace {

[[nodiscard]] Afire::SceneDocument MakeNamedEmptyScene(const char* name) {
    Afire::SceneDocument document{};
    document.header.name = Afire::Utf8String(name);
    Afire::EntityRecord entity{};
    entity.id = 1;
    entity.name = Afire::Utf8String("Root");
    document.entities.PushBack(entity);
    return document;
}

}  // namespace

TEST(GameWorldEcsApiP1Test, LayerMaskQueryAndSceneHelpers) {
    Afire::Scene scene;
    Afire::GameWorld& world = scene.GetWorld();

    Afire::GameObject* player = world.Entities().Create();
    player->SetTag("player");
    player->SetLayer(1);

    Afire::GameObject* enemy = world.Entities().Create();
    enemy->SetTag("enemy");
    enemy->SetLayer(2);

    Afire::GameObject* prop = world.Entities().Create();
    prop->SetLayer(3);

    EXPECT_TRUE(player->IsOnLayerMask(Afire::LayerMask::FromLayer(1)));
    EXPECT_FALSE(player->IsOnLayerMask(Afire::LayerMask::FromLayer(2)));

    Afire::Array<Afire::GameObject*> layerTwo;
    EXPECT_EQ(world.QueryObjects().CollectWithLayer(2, layerTwo), 1u);
    EXPECT_EQ(layerTwo[0], enemy);

    Afire::LayerMask combat = Afire::LayerMask::FromLayer(1) | Afire::LayerMask::FromLayer(2);
    Afire::Array<Afire::GameObject*> combatObjects;
    EXPECT_EQ(scene.CollectWithLayerMask(combat, combatObjects), 2u);
    EXPECT_EQ(scene.FindWithTag("player"), player);
    EXPECT_EQ(scene.FindWithLayer(3), prop);

    int visited = 0;
    world.Entities().ForEach(
            [&](Afire::GameObject*) { ++visited; }, Afire::QueryFilter::WithLayerMask(combat));
    EXPECT_EQ(visited, 2);
}

TEST(GameWorldEcsApiP1Test, EntityComponentViewIteratesMatchingArchetype) {
    Afire::GameWorld world;
    Afire::GameObject* withBoth = world.Entities().Create();
    withBoth->AddComponent<Afire::TransformComponent>();
    withBoth->AddComponent<Afire::BillboardComponent>();

    Afire::GameObject* transformOnly = world.Entities().Create();
    transformOnly->AddComponent<Afire::TransformComponent>();

    int matches = 0;
    world.Entities().View<Afire::TransformComponent, Afire::BillboardComponent>().Each(
            [&](Afire::GameObject* object, Afire::TransformComponent&, Afire::BillboardComponent&) {
                ++matches;
                EXPECT_EQ(object, withBoth);
            });
    EXPECT_EQ(matches, 1);

    int objects = 0;
    world.Entities().View<Afire::TransformComponent>().EachObject([&](Afire::GameObject*) { ++objects; });
    EXPECT_EQ(objects, 2);
}

TEST(GameWorldEcsApiP1Test, SceneEntityRefValidatesExpectedScene) {
    Afire::GameWorld world;
    Afire::GameObject* persistent = world.Entities().Create();
    persistent->MarkPersistent();
    EXPECT_TRUE(persistent->IsPersistent());

    Afire::GameObject* levelObject = world.Entities().Create();
    levelObject->SetSceneInstanceId(7);

    const Afire::SceneEntityRef levelRef = Afire::SceneEntityRef::FromObject(*levelObject);
    EXPECT_EQ(world.TryResolve(levelRef.GetHandle()), levelObject);
    EXPECT_EQ(levelRef.TryResolve(world), levelObject);

    const Afire::SceneEntityRef wrongScene{levelObject->GetHandle(), 99};
    EXPECT_EQ(wrongScene.TryResolve(world), nullptr);

    const Afire::SceneEntityRef persistentFromLevel{persistent->GetHandle(), 7};
    EXPECT_EQ(persistentFromLevel.TryResolve(world), persistent);

    world.DestroyGameObjectImmediate(levelObject);
    EXPECT_EQ(levelRef.TryResolve(world), nullptr);
}

TEST(GameWorldEcsApiP1Test, PrefabOverrideMapAppliesByNameAndRoots) {
    Afire::GameWorld world;
    const Afire::SceneInstanceId instanceId = 42;

    Afire::GameObject* root = world.Entities().Create();
    root->SetSceneInstanceId(instanceId);
    root->GetName() = Afire::Utf8String("Root");
    root->AddComponent<Afire::TransformComponent>();

    Afire::GameObject* child = world.Entities().Create();
    child->SetSceneInstanceId(instanceId);
    child->GetName() = Afire::Utf8String("Turret");
    ASSERT_TRUE(world.Entities().SetParent(child, root));

    Afire::PrefabOverrideMap overrides;
    overrides.Object("").SetLocalPosition(Afire::Vector3{10.0F, 0.0F, 0.0F});
    overrides.Object("Turret").SetTag("enemy").SetLayer(4).SetEnabled(false);
    overrides.Apply(world, instanceId);

    EXPECT_FLOAT_EQ(root->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.x, 10.0F);
    EXPECT_EQ(child->GetTag(), Afire::Utf8String("enemy"));
    EXPECT_EQ(child->GetLayer(), 4u);
    EXPECT_FALSE(child->IsEnabled());
}

TEST(GameWorldEcsApiP1Test, SceneManagerNamedRegistry) {
    Afire::GameWorld world;
    Afire::SceneManager scenes{world};

    const Afire::SceneDocument hub = MakeNamedEmptyScene("Hub");
    const Afire::SceneDocument arena = MakeNamedEmptyScene("Arena");

    Afire::SceneLoadOptions hubOpts{};
    hubOpts.sceneName = Afire::Utf8String("Hub");
    hubOpts.additive = true;
    const Afire::SceneInstanceId hubId = scenes.BeginLoadSceneAsync(hub, "memory://hub", hubOpts);
    ASSERT_NE(hubId, Afire::kInvalidSceneInstanceId);

    Afire::SceneLoadOptions arenaOpts{};
    arenaOpts.sceneName = Afire::Utf8String("Arena");
    arenaOpts.additive = true;
    const Afire::SceneInstanceId arenaId = scenes.BeginLoadSceneAsync(arena, "memory://arena", arenaOpts);
    ASSERT_NE(arenaId, Afire::kInvalidSceneInstanceId);

    EXPECT_EQ(scenes.FindSceneByName("Hub"), hubId);
    EXPECT_EQ(scenes.FindSceneByName("Arena"), arenaId);
    EXPECT_EQ(scenes.FindSceneByName("Missing"), Afire::kInvalidSceneInstanceId);

    ASSERT_NE(scenes.TryGetSceneName(hubId), nullptr);
    EXPECT_EQ(*scenes.TryGetSceneName(hubId), Afire::Utf8String("Hub"));
    ASSERT_NE(scenes.TryGetScenePath(arenaId), nullptr);
    EXPECT_EQ(*scenes.TryGetScenePath(arenaId), Afire::Utf8String("memory://arena"));

    Afire::Array<Afire::SceneInstanceId> loaded;
    scenes.CollectLoadedScenes(loaded);
    EXPECT_EQ(loaded.GetSize(), 2u);

    Afire::Array<Afire::GameObject*> roots;
    EXPECT_GE(scenes.CollectSceneRoots(hubId, roots), 1u);
}
