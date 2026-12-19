#pragma once

#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/camera/Camera2DComponent.hpp"
#include "afire/ecs/components/camera/Camera2DRigComponent.hpp"
#include "afire/ecs/components/rendering/RenderLayerComponent.hpp"
#include "afire/ecs/components/rendering/SortingGroupComponent.hpp"
#include "afire/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"
#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/render/scene/SceneBlendMode.hpp"
#include "afire/scene/submit/RenderLayerRegistry.hpp"

namespace Afire {

/**
 * Farming-RPG-style 2D showcase for <c>RenderLayerComponent</c> and <c>SortingGroupComponent</c>
 * using Kenney platformer tiles, farmer sprites, and crop items (with procedural fallbacks).
 */
class RenderLayers2DDemo {
public:
    static constexpr std::uint32_t kFarmMapW = 14U;
    static constexpr std::uint32_t kFarmMapH = 8U;
    static constexpr float kTileWorld = 1.0F;
    static constexpr std::uint32_t kFarmerAtlasRows = 1U;
    static constexpr float kFarmerDrawScaleX = 0.9F;
    static constexpr float kFarmerDrawScaleY = 1.05F;

    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);

    void Unload(Afire::GameWorld& w);

    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context);

    void Render(Afire::Scene& /*scene*/, Afire::GameWorld& world, Afire::IEngineContext& context);

private:
    [[nodiscard]] Afire::Vector4 FarmTileUv(std::uint32_t tileOneBased) const noexcept;
    [[nodiscard]] Afire::Vector4 FarmerFrameUv(std::uint32_t frameIndex) const noexcept;

    Afire::Array<Afire::GameObject*> roots{};
    Afire::GameObject* mainCameraGo = nullptr;
    Afire::Camera2DComponent* mainCamera = nullptr;

    Afire::SharedPtr<Afire::Texture2D> farmTilesTex{};
    Afire::SharedPtr<Afire::Texture2D> farmerAtlasTex{};
    Afire::SharedPtr<Afire::Texture2D> cropItemTex{};
    bool usingKenneyTiles = false;
    bool usingKenneyFarmer = false;
    bool usingKenneyCrop = false;
    std::uint32_t farmerAtlasCols = 3U;

    Afire::GameObject* brokenShadowGo = nullptr;
    Afire::TransformComponent* brokenFarmerTr = nullptr;
    Afire::TransformComponent* brokenHatTr = nullptr;
    Afire::SpriteAnimatorComponent* brokenFarmerAnim = nullptr;

    Afire::TransformComponent* groupedRootTr = nullptr;
    Afire::TransformComponent* groupedFarmerTr = nullptr;
    Afire::SpriteAnimatorComponent* groupedFarmerAnim = nullptr;

    Afire::GameObject* fxSparkleGo = nullptr;

    Afire::GameObject* hudGo = nullptr;
    Afire::TextOverlayComponent* hudText = nullptr;

    bool brokenShadowOnTop = true;
    bool brokenFacingLeft = false;
    bool groupedFacingLeft = false;
    float sceneTime = 0.0F;
};

}  // namespace Afire
