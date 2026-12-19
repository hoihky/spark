#pragma once

#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ai/path/GridPathfinder.hpp"
#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapAutotileComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapGameplayGridComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapTileAnimatorComponent.hpp"
#include "afire/ecs/components/physics/2d/TilemapCollider2DComponent.hpp"
#include "afire/scene/core/load/SceneLoadSession.hpp"
#include "afire/scene/core/load/SceneManager.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/scene/tilemap/TilemapEditSession.hpp"

#include <cstdint>

namespace Afire {

/**
 * Small overworld-style map demonstrating tile animation, stacked tilemap layers,
 * gameplay-grid pathfinding, and autotiled grass terrain.
 *
 * Left-click: set path goal (A* on baked walkability). Player follows the polyline.
 */
class TilemapShowcase2DDemo {
public:
    static constexpr int kCols = 22;
    static constexpr int kRows = 14;
    static constexpr float kTileWorld = 1.0F;

    static constexpr std::uint16_t kTileGrassPaint = 0U;
    static constexpr std::uint16_t kTileGrassEdge = 1U;
    static constexpr std::uint16_t kTileWall = 2U;
    static constexpr std::uint16_t kTileWaterA = 3U;
    static constexpr std::uint16_t kTileWaterB = 4U;
    static constexpr std::uint16_t kTileProp = 5U;
    static constexpr std::uint16_t kTilePlayerIcon = 6U;

    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);
    void Unload(Afire::GameWorld& w);
    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context);
    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);

private:
    /** After TMX import, restores 22×14 procedural map size, showcase atlas, and layer setup. */
    void RestoreProceduralTilemap();
    void BuildLevel();
    void BuildObjectMarkers(Afire::TilemapObjectLayerComponent& objects, std::uint32_t layerIndex);
    void ClearPathMarkers();
    void ShowPath(const Array<GridPathfinder::Cell>& cells);
    [[nodiscard]] bool PickCell(Afire::IEngineContext& context, float mx, float my, int& outX, int& outY) const;
    void EnsureEditSessionAttached(Afire::GameWorld& world);

    void LoadLevelSceneFromFile(Afire::GameWorld& w);

    Afire::Array<Afire::GameObject*> roots{};
    Afire::SharedPtr<Afire::Texture2D> atlasTex{};
    Afire::GameObject* boardGo = nullptr;
    Afire::TilemapComponent* tilemap = nullptr;
    Afire::TilemapGameplayGridComponent* gameplayGrid = nullptr;
    Afire::GameObject* playerGo = nullptr;
    Afire::GameObject* hudGo = nullptr;
    Afire::TextOverlayComponent* hudText = nullptr;
    Afire::Array<Afire::GameObject*> pathMarkers{};

    Afire::Camera2D camera{};
    Afire::Vector2 playerPos{3.5F, 3.5F};
    Afire::Vector2 pathTarget{3.5F, 3.5F};
    Array<GridPathfinder::Cell> pathCells{};
    std::size_t pathStep = 0;
    float moveSpeed = 4.5F;
    Utf8String tmxStatus{};
    Afire::TilemapEditSession editSession{};
    bool editSessionAttached = false;
    Afire::UniquePtr<Afire::SceneManager> sceneManager;
    Afire::UniquePtr<Afire::SceneLoadSession> levelLoadSession;
    Afire::SceneInstanceId levelSceneId = Afire::kInvalidSceneInstanceId;
};

}  // namespace Afire
