#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/water/WaterBodyComponent.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/world/WorldRendering.hpp"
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

TEST(LitSceneWaterFillTest, FillLitRoutesWaterBodiesToWaterDrawsOnly) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    ASSERT_NE(object, nullptr);
    Afire::WaterBodyComponent* water = object->AddComponent<Afire::WaterBodyComponent>();
    water->OnAttach(*object);
    object->AddComponent<Afire::MeshComponent>(
            Afire::SharedPtr<Afire::Mesh>{},
            Afire::SceneMeshSlot::GroundPlane,
            Afire::Vector3{24.0F, 1.0F, 24.0F});

    Afire::SceneRenderParams params{};
    NoOpEngineContext context{};
    Afire::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(
            context,
            Afire::Matrix4::Identity,
            {0.0F, 0.0F, 10.0F},
            options,
            params);

    EXPECT_EQ(params.waterDraws.GetSize(), 1U);
    EXPECT_EQ(params.draws.GetSize(), 0U);
    EXPECT_EQ(params.transparentDraws.GetSize(), 0U);
}