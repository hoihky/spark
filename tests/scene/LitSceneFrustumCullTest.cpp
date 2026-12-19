#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/AxisAlignedBox.hpp"
#include "afire/math/Frustum.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/core/ScenePartitionKind.hpp"
#include "afire/scene/core/SceneDrawableFrustumSink.hpp"
#include "afire/scene/core/world/WorldRendering.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/render/scene/SceneGroundExtent.hpp"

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

void AddCharacterStyleGround(Afire::GameWorld& world, const float uniformScale) {
    Afire::GameObject* object = world.CreateGameObject();
    Afire::TransformComponent* transform = object->AddComponent<Afire::TransformComponent>();
    transform->SetUniformScale(uniformScale);
    auto mesh = Afire::MakeShared<Afire::Mesh>();
    *mesh = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent, 8.0F);
    object->AddComponent<Afire::MeshComponent>(mesh, Afire::SceneMeshSlot::GroundPlane, Afire::Vector3::One);
}

void AddUnitCube(Afire::GameWorld& world, const Afire::Vector3& position) {
    Afire::GameObject* object = world.CreateGameObject();
    if (object == nullptr) {
        return;
    }
    Afire::TransformComponent* transform = object->GetComponent<Afire::TransformComponent>();
    if (transform == nullptr) {
        transform = object->AddComponent<Afire::TransformComponent>();
    }
    transform->SetTranslation(position);
    object->AddComponent<Afire::MeshComponent>(
            Afire::SharedPtr<Afire::Mesh>{},
            Afire::SceneMeshSlot::UnitCube,
            Afire::Vector3{0.6F, 0.6F, 0.6F});
}

[[nodiscard]] std::size_t CountMeshDraws(const Afire::SceneRenderParams& params) {
    return params.draws.GetSize() + params.transparentDraws.GetSize();
}

struct LitSceneFrustumSetup {
    Afire::Matrix4 viewProjection{};
    Afire::Vector3 cameraPosition{};
};

[[nodiscard]] LitSceneFrustumSetup MakeLitSceneFrustumSetup() {
    LitSceneFrustumSetup out{};
    out.cameraPosition = {0.0F, 2.0F, 8.0F};
    const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(1.0471975F, 16.0F / 9.0F, 0.1F, 500.0F);
    const Afire::Matrix4 view = Afire::Matrix4::LookAt(out.cameraPosition, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    out.viewProjection = proj * view;
    return out;
}

void FillLitScene(
        Afire::GameWorld& world,
        Afire::IEngineContext& context,
        const LitSceneFrustumSetup& frustum,
        const Afire::LitSceneSubmitOptions& options,
        Afire::SceneRenderParams& outParams) {
    world.Rendering().FillLit(
            context, frustum.viewProjection, frustum.cameraPosition, options, outParams);
}

}  // namespace

struct CountingDrawableSink final : Afire::DrawableFrustumSink {
    int count = 0;
    void OnDrawable(
            Afire::GameObject* /*object*/,
            const Afire::MeshComponent& /*mesh*/,
            const Afire::MaterialComponent* /*material*/,
            const Afire::Matrix4& /*worldMatrix*/) override {
        ++count;
    }
};

TEST(LitSceneFrustumCullTest, DispatchBruteForceDropsOutsideFrustum) {
    const LitSceneFrustumSetup frustum = MakeLitSceneFrustumSetup();
    Afire::Scene scene;
    scene.SetSpatialPartitionKind(Afire::ScenePartitionKind::BruteForce);
    Afire::GameWorld& world = scene.GetWorld();

    AddUnitCube(world, {0.0F, 0.0F, 0.0F});
    AddUnitCube(world, {120.0F, 0.0F, 0.0F});

    CountingDrawableSink sink;
    Afire::DispatchDrawableFrustumCull(
            scene, frustum.viewProjection, Afire::ScenePartitionKind::BruteForce, sink);
    EXPECT_EQ(sink.count, 1);
}

class LitSceneFrustumCullTest : public ::testing::TestWithParam<Afire::ScenePartitionKind> {};

TEST_P(LitSceneFrustumCullTest, FrustumCullOmitsDrawablesBehindCamera) {
    const Afire::ScenePartitionKind partition = GetParam();
    ASSERT_NE(partition, Afire::ScenePartitionKind::None);

    Afire::Scene scene;
    scene.SetSpatialPartitionKind(partition);
    Afire::GameWorld& world = scene.GetWorld();

    const LitSceneFrustumSetup frustum = MakeLitSceneFrustumSetup();
    const Afire::Frustum viewFrustum = Afire::Frustum::FromColumnMajorViewProjection(frustum.viewProjection);
    const Afire::AxisAlignedBox visible = Afire::AxisAlignedBox::FromMinMax(
            {-0.5F, -0.5F, -0.5F},
            {0.5F, 0.5F, 0.5F});
    Afire::Matrix4 farWorld = Afire::Matrix4::Identity;
    farWorld.m[12] = 120.0F;
    Afire::Vector3 farMin{};
    Afire::Vector3 farMax{};
    Afire::AxisAlignedBox::EncapsulateTransformedLocal(
            {-0.5F, -0.5F, -0.5F},
            {0.5F, 0.5F, 0.5F},
            farWorld,
            farMin,
            farMax);
    const Afire::AxisAlignedBox culledOut = Afire::AxisAlignedBox::FromMinMax(farMin, farMax);
    ASSERT_TRUE(viewFrustum.Intersects(visible));
    ASSERT_FALSE(viewFrustum.Intersects(culledOut));

    AddUnitCube(world, {0.0F, 0.0F, 0.0F});
    AddUnitCube(world, {120.0F, 0.0F, 0.0F});

    NoOpEngineContext context;

    Afire::SceneRenderParams unculled{};
    Afire::LitSceneSubmitOptions noScene{};
    noScene.WithSceneForCulling(nullptr);
    FillLitScene(world, context, frustum, noScene, unculled);

    Afire::SceneRenderParams culled{};
    Afire::LitSceneSubmitOptions withScene{};
    withScene.WithSceneForCulling(&scene);
    FillLitScene(world, context, frustum, withScene, culled);

    EXPECT_EQ(CountMeshDraws(unculled), 2U);
    EXPECT_EQ(CountMeshDraws(culled), 1U);
}

INSTANTIATE_TEST_SUITE_P(
        PartitionModes,
        LitSceneFrustumCullTest,
        ::testing::Values(
                Afire::ScenePartitionKind::BoundingVolumeHierarchy,
                Afire::ScenePartitionKind::Octree,
                Afire::ScenePartitionKind::QuadTree));

TEST(LitSceneFrustumCullTest, ScaledGroundPlaneMeshSurvivesFrustumCull) {
    Afire::Scene scene;
    scene.SetSpatialPartitionKind(Afire::ScenePartitionKind::BoundingVolumeHierarchy);
    Afire::GameWorld& world = scene.GetWorld();

    const LitSceneFrustumSetup frustum = MakeLitSceneFrustumSetup();
    AddCharacterStyleGround(world, 3.0F);
    AddUnitCube(world, {4.0F, 0.0F, -6.0F});

    NoOpEngineContext context;
    Afire::SceneRenderParams unculled{};
    Afire::LitSceneSubmitOptions noScene{};
    noScene.WithSceneForCulling(nullptr);
    FillLitScene(world, context, frustum, noScene, unculled);

    Afire::SceneRenderParams culled{};
    Afire::LitSceneSubmitOptions withScene{};
    withScene.WithSceneForCulling(&scene);
    FillLitScene(world, context, frustum, withScene, culled);

    EXPECT_EQ(CountMeshDraws(unculled), 2U);
    EXPECT_EQ(CountMeshDraws(culled), 2U);
}

TEST(LitSceneFrustumCullTest, ScenePartitionNoneMatchesUnculledWalk) {
    Afire::Scene scene;
    scene.SetSpatialPartitionKind(Afire::ScenePartitionKind::None);
    Afire::GameWorld& world = scene.GetWorld();

    const LitSceneFrustumSetup frustum = MakeLitSceneFrustumSetup();
    const Afire::Frustum viewFrustum = Afire::Frustum::FromColumnMajorViewProjection(frustum.viewProjection);
    const Afire::AxisAlignedBox visible = Afire::AxisAlignedBox::FromMinMax(
            {-0.5F, -0.5F, -0.5F},
            {0.5F, 0.5F, 0.5F});
    Afire::Matrix4 farWorld = Afire::Matrix4::Identity;
    farWorld.m[12] = 120.0F;
    Afire::Vector3 farMin{};
    Afire::Vector3 farMax{};
    Afire::AxisAlignedBox::EncapsulateTransformedLocal(
            {-0.5F, -0.5F, -0.5F},
            {0.5F, 0.5F, 0.5F},
            farWorld,
            farMin,
            farMax);
    const Afire::AxisAlignedBox culledOut = Afire::AxisAlignedBox::FromMinMax(farMin, farMax);
    ASSERT_TRUE(viewFrustum.Intersects(visible));
    ASSERT_FALSE(viewFrustum.Intersects(culledOut));

    AddUnitCube(world, {0.0F, 0.0F, 0.0F});
    AddUnitCube(world, {120.0F, 0.0F, 0.0F});

    NoOpEngineContext context;

    Afire::SceneRenderParams unculled{};
    Afire::LitSceneSubmitOptions noScene{};
    noScene.WithSceneForCulling(nullptr);
    FillLitScene(world, context, frustum, noScene, unculled);

    Afire::SceneRenderParams withScene{};
    Afire::LitSceneSubmitOptions sceneOpt{};
    sceneOpt.WithSceneForCulling(&scene);
    FillLitScene(world, context, frustum, sceneOpt, withScene);

    EXPECT_EQ(CountMeshDraws(unculled), CountMeshDraws(withScene));
    EXPECT_EQ(CountMeshDraws(withScene), 2U);
}