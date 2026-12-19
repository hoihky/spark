#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/RigidMeshInstancedBatchComponent.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/SceneMeshInstancedBatch.hpp"
#include "afire/scene/submit/MeshInstancedSceneCollector.hpp"
#include "afire/scene/submit/SceneMeshInstancedShadowCast.hpp"

TEST(MeshInstancedShadowCastTest, UnitCubeBatchEligibleByDefault) {
    Afire::GameWorld world{};
    Afire::GameObject* root = world.CreateGameObject();
    root->AddComponent<Afire::MeshComponent>(Afire::SharedPtr<Afire::Mesh>{}, Afire::SceneMeshSlot::UnitCube,
                                             Afire::Vector3::One);
    root->AddComponent<Afire::RigidMeshInstancedBatchComponent>()->ConfigureGrid(2, 2, 1.0F);

    Afire::SceneRenderParams params{};
    const auto findTexture = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*,
                                Afire::Vector2*) -> std::int32_t { return -1; };
    Afire::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    ASSERT_EQ(params.meshInstancedBatches.GetSize(), 1U);
    const Afire::SceneMeshInstancedBatch& batch = params.meshInstancedBatches[0];
    EXPECT_TRUE(Afire::SceneMeshInstancedBatchCastsDirectionalShadow(batch));
    EXPECT_EQ(Afire::CountMeshInstancedShadowCastBatches(params), 1U);
    EXPECT_NE(batch.GetDrawTemplate().shadowFlags & Afire::kSceneShadowCast, 0);
}

TEST(MeshInstancedShadowCastTest, MaterialCastOverrideDisablesBatch) {
    Afire::GameWorld world{};
    Afire::GameObject* root = world.CreateGameObject();
    root->AddComponent<Afire::MeshComponent>(Afire::SharedPtr<Afire::Mesh>{}, Afire::SceneMeshSlot::UnitCube,
                                             Afire::Vector3::One);
    Afire::MaterialComponent* mat = root->AddComponent<Afire::MaterialComponent>();
    mat->SetShadowCastOverride(false);
    root->AddComponent<Afire::RigidMeshInstancedBatchComponent>()->ConfigureGrid(1, 1, 1.0F);

    Afire::SceneRenderParams params{};
    const auto findTexture = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*,
                                Afire::Vector2*) -> std::int32_t { return -1; };
    Afire::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    ASSERT_EQ(params.meshInstancedBatches.GetSize(), 1U);
    EXPECT_FALSE(Afire::SceneMeshInstancedBatchCastsDirectionalShadow(params.meshInstancedBatches[0]));
    EXPECT_EQ(Afire::CountMeshInstancedShadowCastBatches(params), 0U);
}