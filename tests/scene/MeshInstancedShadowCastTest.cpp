#include <gtest/gtest.h>

#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/rendering/MaterialComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/ecs/components/rendering/RigidMeshInstancedBatchComponent.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/mesh/SceneMeshInstancedBatch.hpp"
#include "spark/scene/submit/MeshInstancedSceneCollector.hpp"
#include "spark/scene/submit/SceneMeshInstancedShadowCast.hpp"

TEST(MeshInstancedShadowCastTest, UnitCubeBatchEligibleByDefault) {
    Spark::GameWorld world{};
    Spark::GameObject* root = world.CreateGameObject();
    root->AddComponent<Spark::MeshComponent>(Spark::SharedPtr<Spark::Mesh>{}, Spark::SceneMeshSlot::UnitCube,
                                             Spark::Vector3::One);
    root->AddComponent<Spark::RigidMeshInstancedBatchComponent>()->ConfigureGrid(2, 2, 1.0F);

    Spark::SceneRenderParams params{};
    const auto findTexture = [](const Spark::SharedPtr<Spark::Texture2D>&, Spark::Vector2*,
                                Spark::Vector2*) -> std::int32_t { return -1; };
    Spark::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    ASSERT_EQ(params.meshInstancedBatches.GetSize(), 1U);
    const Spark::SceneMeshInstancedBatch& batch = params.meshInstancedBatches[0];
    EXPECT_TRUE(Spark::SceneMeshInstancedBatchCastsDirectionalShadow(batch));
    EXPECT_EQ(Spark::CountMeshInstancedShadowCastBatches(params), 1U);
    EXPECT_NE(batch.GetDrawTemplate().shadowFlags & Spark::kSceneShadowCast, 0);
}

TEST(MeshInstancedShadowCastTest, MaterialCastOverrideDisablesBatch) {
    Spark::GameWorld world{};
    Spark::GameObject* root = world.CreateGameObject();
    root->AddComponent<Spark::MeshComponent>(Spark::SharedPtr<Spark::Mesh>{}, Spark::SceneMeshSlot::UnitCube,
                                             Spark::Vector3::One);
    Spark::MaterialComponent* mat = root->AddComponent<Spark::MaterialComponent>();
    mat->SetShadowCastOverride(false);
    root->AddComponent<Spark::RigidMeshInstancedBatchComponent>()->ConfigureGrid(1, 1, 1.0F);

    Spark::SceneRenderParams params{};
    const auto findTexture = [](const Spark::SharedPtr<Spark::Texture2D>&, Spark::Vector2*,
                                Spark::Vector2*) -> std::int32_t { return -1; };
    Spark::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    ASSERT_EQ(params.meshInstancedBatches.GetSize(), 1U);
    EXPECT_FALSE(Spark::SceneMeshInstancedBatchCastsDirectionalShadow(params.meshInstancedBatches[0]));
    EXPECT_EQ(Spark::CountMeshInstancedShadowCastBatches(params), 0U);
}