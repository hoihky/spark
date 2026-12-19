#include <gtest/gtest.h>

#include "afire/ecs/components/lighting/PointLightComponent.hpp"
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

TEST(LitSceneSubmitShadowPriorityTest, FillLitCopiesPointLightShadowPriority) {
    Afire::GameWorld world{};
    Afire::GameObject* lamp = world.CreateGameObject();
    auto* pl = lamp->AddComponent<Afire::PointLightComponent>();
    pl->SetCastsShadow(true);
    pl->SetShadowPriority(42);

    Afire::SceneRenderParams params{};
    NoOpEngineContext context{};
    Afire::Matrix4 viewProj{};
    Afire::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(context, viewProj, Afire::Vector3{}, options, params);

    ASSERT_EQ(params.pointLights.GetSize(), 1U);
    EXPECT_EQ(params.pointLights[0].shadowPriority, 42);
    EXPECT_TRUE(params.pointLights[0].castsShadow);
}