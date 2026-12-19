#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/animation/SkinnedAnimationBudgetComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "afire/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "afire/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/water/WaterBodyComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/physics/3d/CollisionFilter3D.hpp"
#include "afire/physics/PhysicsSubsystem.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/world/WorldRendering.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"
#include "afire/scene/texture/Texture2D.hpp"

#include <cmath>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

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

struct GoldenCamera {
    Afire::Matrix4 viewProjection{};
    Afire::Vector3 position{0.0F, 2.0F, 8.0F};
};

[[nodiscard]] GoldenCamera MakeGoldenCamera() {
    GoldenCamera cam{};
    const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(1.0471975F, 16.0F / 9.0F, 0.1F, 500.0F);
    const Afire::Matrix4 view = Afire::Matrix4::LookAt(cam.position, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    cam.viewProjection = proj * view;
    return cam;
}

Afire::GameObject* AddStaticFloor(Afire::GameWorld& world) {
    Afire::GameObject* floor = world.CreateGameObject();
    floor->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, -0.5F, 0.0F});
    auto* box = floor->AddComponent<Afire::BoxCollider3DComponent>(Afire::Vector3{12.0F, 0.5F, 12.0F});
    box->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));
    box->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());
    return floor;
}

Afire::GameObject* AddPhysicsBall(Afire::GameWorld& world) {
    Afire::GameObject* ball = world.CreateGameObject();
    ball->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 5.0F, 0.0F});
    auto* sphere = ball->AddComponent<Afire::SphereCollider3DComponent>(0.25F);
    sphere->SetCategoryBits(Afire::CollisionFilter3D::DefaultCategory());
    sphere->SetMaskBits(Afire::CollisionFilter3D::AllLayersMask());
    ball->AddComponent<Afire::Rigidbody3DComponent>();
    return ball;
}

void AddOpaqueCube(Afire::GameWorld& world, const Afire::Vector3& position) {
    Afire::GameObject* object = world.CreateGameObject();
    object->AddComponent<Afire::TransformComponent>()->SetTranslation(position);
    object->AddComponent<Afire::MeshComponent>(
            Afire::SharedPtr<Afire::Mesh>{},
            Afire::SceneMeshSlot::UnitCube,
            Afire::Vector3{0.5F, 0.5F, 0.5F});
}

void AddWater(Afire::GameWorld& world) {
    Afire::GameObject* object = world.CreateGameObject();
    auto* water = object->AddComponent<Afire::WaterBodyComponent>();
    water->OnAttach(*object);
    object->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, -0.2F, 0.0F});
    object->AddComponent<Afire::MeshComponent>(
            Afire::SharedPtr<Afire::Mesh>{},
            Afire::SceneMeshSlot::GroundPlane,
            Afire::Vector3{16.0F, 1.0F, 16.0F});
}

void AddSprite(Afire::GameWorld& world) {
    Afire::GameObject* object = world.CreateGameObject();
    object->AddComponent<Afire::TransformComponent>()->SetTranslation({-1.5F, 0.5F, 0.0F});
    auto tex = Afire::MakeShared<Afire::Texture2D>();
    *tex = Afire::Texture2D::CreateCheckerboard(
            4, 4, Afire::Vector3{0.2F, 0.4F, 1.0F}, Afire::Vector3{0.8F, 0.9F, 1.0F});
    object->AddComponent<Afire::SpriteComponent>(tex, Afire::Vector4{1.0F, 1.0F, 1.0F, 1.0F}, Afire::Vector4{0, 0, 1, 1}, 0);
}

void AddSkinnedFoxPair(Afire::GameWorld& world, const Afire::SkinnedGltfAsset& asset) {
    for (std::size_t i = 0; i < 2; ++i) {
        Afire::GameObject* character = world.CreateGameObject();
        character->AddComponent<Afire::TransformComponent>()->SetTranslation({static_cast<float>(i) * 2.5F, 0.0F, 0.0F});
        character->AddComponent<Afire::AnimatorComponent>(asset.skeleton, 1U, 1.0F);
        character->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);
    }
}

NoOpEngineContext gContext{};

}  // namespace

TEST(FullFrameIntegrationGoldenTest, FixedPhysicsStepBudgetCapsAndSubmitCounts) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset foxAsset = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    ASSERT_TRUE(static_cast<bool>(foxAsset.skeleton));
    ASSERT_TRUE(static_cast<bool>(foxAsset.mesh));

    Afire::GameObject* policy = world.CreateGameObject();
    auto* budgetPolicy = policy->AddComponent<Afire::SkinnedAnimationBudgetComponent>();
    budgetPolicy->SetMaxPaletteUpdatesPerFrame(1);
    budgetPolicy->SetMaxSkinnedDrawsPerFrame(2);
    budgetPolicy->SetPaletteCacheEnabled(false);

    AddStaticFloor(world);
    Afire::GameObject* ball = AddPhysicsBall(world);
    AddOpaqueCube(world, {4.0F, 0.5F, -2.0F});
    AddWater(world);
    AddSprite(world);
    AddSkinnedFoxPair(world, foxAsset);

    Afire::PhysicsSubsystem physics{};
    physics.GetWorld3D().GetSettings().gravityY = -10.0F;
    physics.GetWorld3D().GetSettings().fixedSimulationTimestep = 1.0F / 60.0F;
    physics.GetWorld3D().GetSettings().maxFixedSimulationStepsPerFrame = 4;
    physics.GetWorld3D().GetSettings().substeps = 1;

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 60.0F;
    physics.SimulateAll3D(world, timing);

    const float ballY = ball->GetComponent<Afire::TransformComponent>()->GetLocalTransform().translation.y;
    EXPECT_NEAR(ballY, 4.99722242F, 1.0e-4F);

    const Afire::SkinnedAnimationBudget& budgetBeforeSubmit = world.GetSkinnedAnimationService().GetBudget();
    EXPECT_EQ(budgetBeforeSubmit.GetPaletteUpdatesUsed(), 0U);
    EXPECT_EQ(budgetBeforeSubmit.GetSkinnedDrawsSubmitted(), 0U);

    Afire::SceneRenderParams params{};
    const GoldenCamera camera = MakeGoldenCamera();
    Afire::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(gContext, camera.viewProjection, camera.position, options, params);

    EXPECT_EQ(params.draws.GetSize(), 3U);
    EXPECT_EQ(params.waterDraws.GetSize(), 1U);
    EXPECT_EQ(params.sprites.GetSize(), 1U);
    EXPECT_EQ(params.transparentDraws.GetSize(), 0U);

    const Afire::SkinnedAnimationBudget& budget = world.GetSkinnedAnimationService().GetBudget();
    EXPECT_EQ(budget.GetPaletteUpdatesUsed(), 1U);
    EXPECT_EQ(budget.GetPaletteFallbacksToBindPose(), 1U);
    EXPECT_EQ(budget.GetSkinnedDrawsSubmitted(), 2U);
}