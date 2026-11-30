#include <gtest/gtest.h>

#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/ecs/components/rendering/MeshLodComponent.hpp"
#include "spark/ecs/components/rendering/RigidMeshInstancedBatchComponent.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/lod/MeshLodLevel.hpp"
#include "spark/scene/submit/MeshInstancedSceneCollector.hpp"

TEST(MeshInstancedLodBucketTest, SplitsInstancesAcrossLodTemplates) {
    Spark::GameWorld world{};
    Spark::GameObject* root = world.CreateGameObject();

    root->AddComponent<Spark::MeshComponent>(
            Spark::SharedPtr<Spark::Mesh>{}, Spark::SceneMeshSlot::UnitCube, Spark::Vector3::One);
    auto* batch = root->AddComponent<Spark::RigidMeshInstancedBatchComponent>();
    batch->ConfigureGrid(4, 1, 5.0F);

    auto* lod = root->AddComponent<Spark::MeshLodComponent>();
    Spark::MeshLodLevel nearLevel{};
    nearLevel.minDistance = 0.0F;
    nearLevel.meshSlot = Spark::SceneMeshSlot::UnitCube;
    lod->GetLevels().PushBack(nearLevel);
    Spark::MeshLodLevel farLevel{};
    farLevel.minDistance = 5.0F;
    farLevel.meshSlot = Spark::SceneMeshSlot::GroundPlane;
    lod->GetLevels().PushBack(farLevel);

    Spark::SceneRenderParams params{};
    params.cameraPositionWorld = Spark::Vector3::Zero;

    const auto findTexture = [](const Spark::SharedPtr<Spark::Texture2D>&, Spark::Vector2*,
                                Spark::Vector2*) -> std::int32_t { return -1; };

    Spark::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    ASSERT_EQ(params.meshInstances.GetSize(), 4U);
    ASSERT_EQ(params.meshInstancedBatches.GetSize(), 2U);

    std::uint32_t unitCubeCount = 0U;
    std::uint32_t groundCount = 0U;
    for (std::size_t i = 0; i < params.meshInstancedBatches.GetSize(); ++i) {
        const auto& b = params.meshInstancedBatches[i];
        if (b.GetDrawTemplate().mesh == Spark::SceneMeshSlot::UnitCube) {
            unitCubeCount += b.GetInstanceCount();
        } else if (b.GetDrawTemplate().mesh == Spark::SceneMeshSlot::GroundPlane) {
            groundCount += b.GetInstanceCount();
        }
    }
    EXPECT_EQ(unitCubeCount, 2U);
    EXPECT_EQ(groundCount, 2U);
}

TEST(MeshInstancedLodBucketTest, CulledLodLevelDropsInstances) {
    Spark::GameWorld world{};
    Spark::GameObject* root = world.CreateGameObject();
    root->AddComponent<Spark::MeshComponent>(
            Spark::SharedPtr<Spark::Mesh>{}, Spark::SceneMeshSlot::UnitCube, Spark::Vector3::One);
    auto* batch = root->AddComponent<Spark::RigidMeshInstancedBatchComponent>();
    batch->ConfigureGrid(1, 1, 1.0F);

    Spark::TransformComponent* tr = root->GetComponent<Spark::TransformComponent>();
    if (tr == nullptr) {
        tr = root->AddComponent<Spark::TransformComponent>();
    }
    tr->SetTranslation({0.0F, 0.0F, 40.0F});

    auto* lod = root->AddComponent<Spark::MeshLodComponent>();
    lod->GetLevels().PushBack(Spark::MeshLodLevel{.minDistance = 0.0F, .meshSlot = Spark::SceneMeshSlot::UnitCube});
    Spark::MeshLodLevel culledFar{};
    culledFar.minDistance = 10.0F;
    culledFar.culled = true;
    lod->GetLevels().PushBack(culledFar);
    lod->SetHorizontalDistance(true);

    Spark::SceneRenderParams params{};
    params.cameraPositionWorld = Spark::Vector3::Zero;

    const auto findTexture = [](const Spark::SharedPtr<Spark::Texture2D>&, Spark::Vector2*,
                                Spark::Vector2*) -> std::int32_t { return -1; };

    Spark::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    EXPECT_EQ(params.meshInstancedBatches.GetSize(), 0U);
    EXPECT_EQ(params.meshInstances.GetSize(), 0U);
}