#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/RigidMeshInstancedBatchComponent.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/scene/submit/SceneMeshInstancedShadowCast.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/submit/MeshInstancedSceneCollector.hpp"

TEST(MeshInstancedSubmitTest, CollectorBuildsOpaqueInstancedBatch) {
    Afire::GameWorld world{};
    Afire::GameObject* root = world.CreateGameObject();
    root->AddComponent<Afire::MeshComponent>(Afire::SharedPtr<Afire::Mesh>{}, Afire::SceneMeshSlot::UnitCube, Afire::Vector3::One);
    auto* batch = root->AddComponent<Afire::RigidMeshInstancedBatchComponent>();
    batch->ConfigureGrid(4, 4, 1.0F);

    Afire::SceneRenderParams params{};
    const auto findTexture = [](const Afire::SharedPtr<Afire::Texture2D>&,
                                Afire::Vector2*,
                                Afire::Vector2*) -> std::int32_t { return -1; };

    Afire::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    ASSERT_EQ(params.meshInstancedBatches.GetSize(), 1U);
    EXPECT_EQ(params.meshInstances.GetSize(), 16U);
    EXPECT_EQ(params.meshInstancedBatches[0].GetInstanceCount(), 16U);
    EXPECT_EQ(params.meshInstancedBatches[0].GetDrawTemplate().mesh, Afire::SceneMeshSlot::UnitCube);
    EXPECT_FLOAT_EQ(params.meshInstancedBatches[0].GetDrawTemplate().opacity, 1.0F);
    EXPECT_TRUE(Afire::SceneMeshInstancedBatchCastsDirectionalShadow(params.meshInstancedBatches[0]));
    EXPECT_NE(params.meshInstancedBatches[0].GetDrawTemplate().shadowFlags & Afire::kSceneShadowCast, 0);
}