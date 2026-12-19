#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/MeshLodComponent.hpp"
#include "afire/ecs/components/rendering/RigidMeshInstancedBatchComponent.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/lod/MeshLodLevel.hpp"
#include "afire/scene/submit/MeshInstancedSceneCollector.hpp"

TEST(MeshInstancedLodBucketTest, SplitsInstancesAcrossLodTemplates) {
    Afire::GameWorld world{};
    Afire::GameObject* root = world.CreateGameObject();

    root->AddComponent<Afire::MeshComponent>(
            Afire::SharedPtr<Afire::Mesh>{}, Afire::SceneMeshSlot::UnitCube, Afire::Vector3::One);
    auto* batch = root->AddComponent<Afire::RigidMeshInstancedBatchComponent>();
    batch->ConfigureGrid(4, 1, 5.0F);

    auto* lod = root->AddComponent<Afire::MeshLodComponent>();
    Afire::MeshLodLevel nearLevel{};
    nearLevel.minDistance = 0.0F;
    nearLevel.meshSlot = Afire::SceneMeshSlot::UnitCube;
    lod->GetLevels().PushBack(nearLevel);
    Afire::MeshLodLevel farLevel{};
    farLevel.minDistance = 5.0F;
    farLevel.meshSlot = Afire::SceneMeshSlot::GroundPlane;
    lod->GetLevels().PushBack(farLevel);

    Afire::SceneRenderParams params{};
    params.cameraPositionWorld = Afire::Vector3::Zero;

    const auto findTexture = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*,
                                Afire::Vector2*) -> std::int32_t { return -1; };

    Afire::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    ASSERT_EQ(params.meshInstances.GetSize(), 4U);
    ASSERT_EQ(params.meshInstancedBatches.GetSize(), 2U);

    std::uint32_t unitCubeCount = 0U;
    std::uint32_t groundCount = 0U;
    for (std::size_t i = 0; i < params.meshInstancedBatches.GetSize(); ++i) {
        const auto& b = params.meshInstancedBatches[i];
        if (b.GetDrawTemplate().mesh == Afire::SceneMeshSlot::UnitCube) {
            unitCubeCount += b.GetInstanceCount();
        } else if (b.GetDrawTemplate().mesh == Afire::SceneMeshSlot::GroundPlane) {
            groundCount += b.GetInstanceCount();
        }
    }
    EXPECT_EQ(unitCubeCount, 2U);
    EXPECT_EQ(groundCount, 2U);
}

TEST(MeshInstancedLodBucketTest, CulledLodLevelDropsInstances) {
    Afire::GameWorld world{};
    Afire::GameObject* root = world.CreateGameObject();
    root->AddComponent<Afire::MeshComponent>(
            Afire::SharedPtr<Afire::Mesh>{}, Afire::SceneMeshSlot::UnitCube, Afire::Vector3::One);
    auto* batch = root->AddComponent<Afire::RigidMeshInstancedBatchComponent>();
    batch->ConfigureGrid(1, 1, 1.0F);

    Afire::TransformComponent* tr = root->GetComponent<Afire::TransformComponent>();
    if (tr == nullptr) {
        tr = root->AddComponent<Afire::TransformComponent>();
    }
    tr->SetTranslation({0.0F, 0.0F, 40.0F});

    auto* lod = root->AddComponent<Afire::MeshLodComponent>();
    lod->GetLevels().PushBack(Afire::MeshLodLevel{.minDistance = 0.0F, .meshSlot = Afire::SceneMeshSlot::UnitCube});
    Afire::MeshLodLevel culledFar{};
    culledFar.minDistance = 10.0F;
    culledFar.culled = true;
    lod->GetLevels().PushBack(culledFar);
    lod->SetHorizontalDistance(true);

    Afire::SceneRenderParams params{};
    params.cameraPositionWorld = Afire::Vector3::Zero;

    const auto findTexture = [](const Afire::SharedPtr<Afire::Texture2D>&, Afire::Vector2*,
                                Afire::Vector2*) -> std::int32_t { return -1; };

    Afire::MeshInstancedSceneCollector collector{};
    collector.CollectInto(world, params, findTexture);

    EXPECT_EQ(params.meshInstancedBatches.GetSize(), 0U);
    EXPECT_EQ(params.meshInstances.GetSize(), 0U);
}