#include <gtest/gtest.h>

#include "afire/core/SharedPtr.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/RenderLayerComponent.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/world/WorldRendering.hpp"
#include "afire/scene/submit/DrawableSortResolver.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"
#include "afire/scene/submit/RenderLayerRegistry.hpp"
#include "afire/scene/submit/SceneDrawListSorter.hpp"
#include "afire/scene/submit/SceneRenderQueue.hpp"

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

TEST(DrawableSortSceneDrawTest, ApplyToSceneDrawItemMapsOverlayLayer) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    const Afire::RenderLayerId overlayId = Afire::RenderLayerRegistry::Instance().FindLayerIdByName("Overlay");
    ASSERT_NE(overlayId, Afire::kInvalidRenderLayerId);
    object->AddComponent<Afire::RenderLayerComponent>(overlayId, 7);

    Afire::SceneDrawItem item{};
    Afire::DrawableSortResolver::ApplyToSceneDrawItem(*object, item, 0);

    EXPECT_EQ(item.renderQueue, Afire::SceneRenderQueue::Overlay);
    EXPECT_EQ(item.drawableSort.sortingLayerOrder, 400);
    EXPECT_EQ(item.drawableSort.sortingOrder, 7);
}

TEST(DrawableSortSceneDrawTest, StableSortOpaqueOrdersBackgroundBeforeOverlayMeshes) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem overlay{};
    overlay.mesh = Afire::SceneMeshSlot::UnitCube;
    overlay.renderQueue = Afire::SceneRenderQueue::Overlay;
    overlay.drawableSort.sortingLayerOrder = 400;
    Afire::SceneDrawItem background{};
    background.mesh = Afire::SceneMeshSlot::UnitCube;
    background.renderQueue = Afire::SceneRenderQueue::Background;
    background.drawableSort.sortingLayerOrder = 0;

    items.PushBack(overlay);
    items.PushBack(background);

    Afire::SceneDrawListSorter::StableSortOpaqueDraws(items);

    ASSERT_EQ(items.GetSize(), 2U);
    EXPECT_EQ(items[0].renderQueue, Afire::SceneRenderQueue::Background);
    EXPECT_EQ(items[1].renderQueue, Afire::SceneRenderQueue::Overlay);
}

TEST(DrawableSortSceneDrawTest, FillLitPropagatesRenderLayerOntoMeshDraw) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    object->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 0.0F, 0.0F});
    const Afire::RenderLayerId overlayId = Afire::RenderLayerRegistry::Instance().FindLayerIdByName("Overlay");
    object->AddComponent<Afire::RenderLayerComponent>(overlayId, 3);
    object->AddComponent<Afire::MeshComponent>(
            Afire::SharedPtr<Afire::Mesh>{},
            Afire::SceneMeshSlot::UnitCube,
            Afire::Vector3{1.0F, 1.0F, 1.0F});

    NoOpEngineContext context{};
    const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(1.0471975F, 16.0F / 9.0F, 0.1F, 500.0F);
    const Afire::Matrix4 view = Afire::Matrix4::LookAt({0.0F, 2.0F, 8.0F}, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    const Afire::Matrix4 viewProjection = proj * view;

    Afire::SceneRenderParams params{};
    Afire::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(context, viewProjection, {0.0F, 2.0F, 8.0F}, options, params);

    ASSERT_EQ(params.draws.GetSize(), 1U);
    EXPECT_EQ(params.draws[0].renderQueue, Afire::SceneRenderQueue::Overlay);
    EXPECT_EQ(params.draws[0].drawableSort.sortingOrder, 3);
}

TEST(DrawableSortSceneDrawTest, PartitionMarksTransparentQueue) {
    Afire::Array<Afire::SceneDrawItem> items;
    Afire::SceneDrawItem transparent{};
    transparent.opacity = 0.4F;

    items.PushBack(transparent);

    Afire::SceneRenderParams params{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(items, params, Afire::Vector3::Zero);

    ASSERT_EQ(params.transparentDraws.GetSize(), 1U);
    EXPECT_EQ(params.transparentDraws[0].renderQueue, Afire::SceneRenderQueue::Transparent);
}