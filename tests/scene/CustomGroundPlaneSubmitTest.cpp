#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/render/scene/SceneGroundExtent.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/world/WorldRendering.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"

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

}  // namespace

TEST(CustomGroundPlaneSubmitTest, FlatCustomGroundMeshSubmitsDoubleSidedLikeGroundPlaneSlot) {
    Afire::GameWorld world{};
    Afire::GameObject* ground = world.CreateGameObject();
    ground->AddComponent<Afire::TransformComponent>()->SetUniformScale(3.0F);
    auto mesh = Afire::MakeShared<Afire::Mesh>();
    *mesh = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent, 16.0F);
    ground->AddComponent<Afire::MeshComponent>(mesh, Afire::Vector3::One);
    ground->AddComponent<Afire::MaterialComponent>();

    Afire::SceneRenderParams params{};
    NoOpEngineContext context{};
    Afire::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(context, Afire::Matrix4::Identity, Afire::Vector3{}, options, params);

    ASSERT_EQ(params.draws.GetSize(), 1U);
    EXPECT_EQ(params.draws[0].mesh, Afire::SceneMeshSlot::Custom);
    EXPECT_TRUE(params.draws[0].doubleSided);
}