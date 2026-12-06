#include <gtest/gtest.h>

#include "spark/ecs/components/lighting/PointLightComponent.hpp"
#include "spark/engine/IEngineContext.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/world/WorldRendering.hpp"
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

TEST(LitSceneSubmitShadowPriorityTest, FillLitCopiesPointLightShadowPriority) {
    Spark::GameWorld world{};
    Spark::GameObject* lamp = world.CreateGameObject();
    auto* pl = lamp->AddComponent<Spark::PointLightComponent>();
    pl->SetCastsShadow(true);
    pl->SetShadowPriority(42);

    Spark::SceneRenderParams params{};
    NoOpEngineContext context{};
    Spark::Matrix4 viewProj{};
    Spark::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(context, viewProj, Spark::Vector3{}, options, params);

    ASSERT_EQ(params.pointLights.GetSize(), 1U);
    EXPECT_EQ(params.pointLights[0].shadowPriority, 42);
    EXPECT_TRUE(params.pointLights[0].castsShadow);
}