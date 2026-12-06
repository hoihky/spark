#include <gtest/gtest.h>

#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/rendering/MaterialComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/engine/IEngineContext.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/render/scene/SceneGroundExtent.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/world/WorldRendering.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/scene/submit/LitSceneSubmitOptions.hpp"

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

}  // namespace

TEST(CustomGroundPlaneSubmitTest, FlatCustomGroundMeshSubmitsDoubleSidedLikeGroundPlaneSlot) {
    Spark::GameWorld world{};
    Spark::GameObject* ground = world.CreateGameObject();
    ground->AddComponent<Spark::TransformComponent>()->SetUniformScale(3.0F);
    auto mesh = Spark::MakeShared<Spark::Mesh>();
    *mesh = Spark::Mesh::CreateGroundPlane(Spark::kSceneGroundHalfExtent, 16.0F);
    ground->AddComponent<Spark::MeshComponent>(mesh, Spark::Vector3::One);
    ground->AddComponent<Spark::MaterialComponent>();

    Spark::SceneRenderParams params{};
    NoOpEngineContext context{};
    Spark::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(context, Spark::Matrix4::Identity(), Spark::Vector3{}, options, params);

    ASSERT_EQ(params.draws.GetSize(), 1U);
    EXPECT_EQ(params.draws[0].mesh, Spark::SceneMeshSlot::Custom);
    EXPECT_TRUE(params.draws[0].doubleSided);
}