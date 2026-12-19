#include <gtest/gtest.h>

#include "afire/core/SharedPtr.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/lighting/PointLight2DComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/rendering/SpriteLighting2DComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/render/sprites2d/SpriteLighting2D.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/world/WorldRendering.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"
#include "afire/scene/texture/Texture2D.hpp"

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

struct Lit2DCamera {
    Afire::Matrix4 viewProjection{};
    Afire::Vector3 position{0.0F, 2.0F, 8.0F};
};

[[nodiscard]] Lit2DCamera MakeLit2DCamera() {
    Lit2DCamera cam{};
    const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(1.0471975F, 16.0F / 9.0F, 0.1F, 500.0F);
    const Afire::Matrix4 view = Afire::Matrix4::LookAt(cam.position, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    cam.viewProjection = proj * view;
    return cam;
}

void FillLit2D(Afire::GameWorld& world, Afire::SceneRenderParams& params) {
    NoOpEngineContext context{};
    const Lit2DCamera cam = MakeLit2DCamera();
    Afire::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(context, cam.viewProjection, cam.position, options, params);
}

[[nodiscard]] Afire::SharedPtr<Afire::Texture2D> MakeCheckerTexture() {
    auto tex = Afire::MakeShared<Afire::Texture2D>();
    *tex = Afire::Texture2D::CreateCheckerboard(
            4, 4, Afire::Vector3{1.0F, 0.0F, 0.0F}, Afire::Vector3{0.0F, 0.0F, 1.0F});
    return tex;
}

NoOpEngineContext gEngine{};

}  // namespace

TEST(LitSceneSubmit2DLightingTest, FillLitCollectsPointLight2DIntoPunctualLights) {
    Afire::GameWorld world{};
    Afire::GameObject* lamp = world.CreateGameObject();
    lamp->AddComponent<Afire::TransformComponent>()->SetTranslation({3.0F, 4.0F, 0.0F});
    auto* light = lamp->AddComponent<Afire::PointLight2DComponent>(Afire::Vector3{0.9F, 0.7F, 0.5F}, 3.25F, 8.0F);
    light->SetLocalOffset({0.5F, -0.25F});
    light->SetWorldZ(0.5F);

    Afire::SceneRenderParams params{};
    FillLit2D(world, params);

    ASSERT_EQ(params.pointLights.GetSize(), 1U);
    const Afire::ScenePointLight& gpu = params.pointLights[0];
    EXPECT_FLOAT_EQ(gpu.positionWorld.x, 3.5F);
    EXPECT_FLOAT_EQ(gpu.positionWorld.y, 3.75F);
    EXPECT_FLOAT_EQ(gpu.positionWorld.z, 0.5F);
    EXPECT_FLOAT_EQ(gpu.range, 8.0F);
    EXPECT_FLOAT_EQ(gpu.intensity, 3.25F);
    EXPECT_FLOAT_EQ(gpu.color.x, 0.9F);
    EXPECT_FLOAT_EQ(gpu.color.y, 0.7F);
    EXPECT_FLOAT_EQ(gpu.color.z, 0.5F);
    EXPECT_FALSE(gpu.castsShadow);
}

TEST(LitSceneSubmit2DLightingTest, FillLitSkipsDisabledPointLight2D) {
    Afire::GameWorld world{};
    Afire::GameObject* lamp = world.CreateGameObject();
    auto* light = lamp->AddComponent<Afire::PointLight2DComponent>();
    light->SetEnabled(false);

    Afire::SceneRenderParams params{};
    FillLit2D(world, params);
    EXPECT_TRUE(params.pointLights.IsEmpty());
}

TEST(LitSceneSubmit2DLightingTest, FillLitPointLight2DUsesEffectiveIntensityAfterFlickerUpdate) {
    Afire::GameWorld world{};
    Afire::GameObject* lamp = world.CreateGameObject();
    auto* light = lamp->AddComponent<Afire::PointLight2DComponent>(Afire::Vector3::One, 4.0F, 6.0F);
    light->SetFlicker(true, 0.5F, 60.0F);

    Afire::FrameTiming timing{};
    timing.deltaTimeSeconds = 1.0F / 120.0F;
    world.UpdateGameObjects(timing, gEngine);
    EXPECT_LT(light->GetEffectiveIntensity(), 4.0F);

    Afire::SceneRenderParams params{};
    FillLit2D(world, params);
    ASSERT_EQ(params.pointLights.GetSize(), 1U);
    EXPECT_FLOAT_EQ(params.pointLights[0].intensity, light->GetEffectiveIntensity());
}

TEST(LitSceneSubmit2DLightingTest, FillLitSpriteLightingCopiesModeAndParams) {
    Afire::GameWorld world{};
    Afire::GameObject* spriteObject = world.CreateGameObject();
    spriteObject->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 0.0F, 0.0F});
    const Afire::SharedPtr<Afire::Texture2D> albedo = MakeCheckerTexture();
    spriteObject->AddComponent<Afire::SpriteComponent>(
            albedo,
            Afire::Vector4{1.0F, 1.0F, 1.0F, 1.0F},
            Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            0);

    auto* lit = spriteObject->AddComponent<Afire::SpriteLighting2DComponent>(
            Afire::SpriteLighting2DMode::PointSoft,
            Afire::Vector4{0.2F, 0.85F, 0.0F, 0.0F},
            Afire::Vector4{1.0F, 2.0F, 3.0F, 4.0F});

    Afire::SceneRenderParams params{};
    FillLit2D(world, params);

    ASSERT_EQ(params.sprites.GetSize(), 1U);
    const Afire::SceneSpriteDraw& draw = params.sprites[0];
    EXPECT_EQ(draw.lightingMode, Afire::SpriteLighting2DMode::PointSoft);
    EXPECT_FLOAT_EQ(draw.lightingParam0.x, 0.2F);
    EXPECT_FLOAT_EQ(draw.lightingParam0.y, 0.85F);
    EXPECT_FLOAT_EQ(draw.lightingParam1.x, 1.0F);
    EXPECT_FLOAT_EQ(draw.lightingParam1.y, 2.0F);
    EXPECT_EQ(lit->GetMode(), Afire::SpriteLighting2DMode::PointSoft);
}

TEST(LitSceneSubmit2DLightingTest, FillLitSpriteLightingMapsNormalAndRampLayers) {
    Afire::GameWorld world{};
    Afire::GameObject* spriteObject = world.CreateGameObject();
    spriteObject->AddComponent<Afire::TransformComponent>()->SetTranslation({1.0F, 0.0F, 0.0F});
    const Afire::SharedPtr<Afire::Texture2D> albedo = MakeCheckerTexture();
    spriteObject->AddComponent<Afire::SpriteComponent>(
            albedo, Afire::Vector4::One, Afire::Vector4{0.1F, 0.2F, 0.9F, 1.0F}, 0);

    auto* lit = spriteObject->AddComponent<Afire::SpriteLighting2DComponent>(
            Afire::SpriteLighting2DMode::Ramp);
    lit->SetNormalMap(MakeCheckerTexture());
    lit->SetRampMap(MakeCheckerTexture());
    lit->SetSyncNormalUvWithSprite(false);
    lit->SetNormalUvRect({0.25F, 0.25F, 0.75F, 0.75F});

    Afire::SceneRenderParams params{};
    FillLit2D(world, params);

    ASSERT_EQ(params.sprites.GetSize(), 1U);
    const Afire::SceneSpriteDraw& draw = params.sprites[0];
    EXPECT_GE(draw.textureLayer, 0);
    EXPECT_GE(draw.normalTextureLayer, 0);
    EXPECT_GE(draw.rampTextureLayer, 0);
    EXPECT_FLOAT_EQ(draw.normalUvRect.x, 0.25F);
    EXPECT_FLOAT_EQ(draw.normalUvRect.y, 0.25F);
    EXPECT_FLOAT_EQ(draw.uvRect.z, 0.9F);
    EXPECT_FLOAT_EQ(draw.normalUvRect.z, 0.75F);
}