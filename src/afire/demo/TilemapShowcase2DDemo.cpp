#include "afire/demo/TilemapShowcase2DDemo.hpp"

#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/scene/tilemap/TilemapGameplayGrid.hpp"
#include "afire/scene/tilemap/TilemapLayer.hpp"
#include "afire/ecs/components/tilemap/TilemapAutotileComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapObjectGizmoComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapObjectLayerComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapMapSourceComponent.hpp"
#include "afire/scene/tilemap/TilemapObjectQuery.hpp"
#include "afire/scene/tilemap/TilemapEditValidator.hpp"
#include "afire/scene/tilemap/TilemapAfireMapExporter.hpp"
#include "afire/scene/tilemap/TilemapObjectSpawnRegistry.hpp"
#include "afire/scene/tilemap/TilemapFileResolve.hpp"
#include "afire/scene/tilemap/TilemapLayerSortMode.hpp"
#include "afire/scene/tilemap/Tileset.hpp"
#include "afire/scene/editor/SceneLevelLoader.hpp"
#include "afire/scene/core/load/SceneLoadSession.hpp"
#include "afire/scene/assets/ScenePathResolver.hpp"
#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Afire {
namespace Detail {

[[nodiscard]] Afire::SharedPtr<Afire::Texture2D> MakeShowcaseAtlas() {
    constexpr std::uint32_t tw = 16;
    constexpr std::uint32_t au = 4;
    constexpr std::uint32_t av = 4;
    constexpr std::uint32_t w = au * tw;
    constexpr std::uint32_t h = av * tw;
    Afire::Texture2D tex(Afire::Utf8String("TilemapShowcaseAtlas"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4U);
    const Afire::Vector3 palette[8] = {
            {0.32F, 0.72F, 0.28F},
            {0.22F, 0.58F, 0.20F},
            {0.45F, 0.36F, 0.28F},
            {0.18F, 0.48F, 0.92F},
            {0.12F, 0.38F, 0.82F},
            {0.12F, 0.42F, 0.16F},
            {0.95F, 0.82F, 0.22F},
            {0.92F, 0.35F, 0.42F},
    };
    for (std::uint32_t ty = 0; ty < av; ++ty) {
        for (std::uint32_t tx = 0; tx < au; ++tx) {
            const std::uint32_t id = ty * au + tx;
            const Afire::Vector3 c = palette[std::min(id, 7U)];
            for (std::uint32_t py = 0; py < tw; ++py) {
                for (std::uint32_t px0 = 0; px0 < tw; ++px0) {
                    const std::uint32_t gx = tx * tw + px0;
                    const std::uint32_t gy = ty * tw + py;
                    const std::size_t di = (static_cast<std::size_t>(gy) * w + gx) * 4U;
                    px[di] = static_cast<std::uint8_t>(std::min(255.0F, c.x * 255.0F));
                    px[di + 1U] = static_cast<std::uint8_t>(std::min(255.0F, c.y * 255.0F));
                    px[di + 2U] = static_cast<std::uint8_t>(std::min(255.0F, c.z * 255.0F));
                    px[di + 3U] = 255;
                }
            }
        }
    }
    tex.SetPixels(w, h, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

[[nodiscard]] Afire::Vector4 TileUv(const std::uint16_t tileId) noexcept {
    constexpr std::uint32_t au = 4;
    constexpr std::uint32_t av = 4;
    const std::uint32_t tx = static_cast<std::uint32_t>(tileId) % au;
    const std::uint32_t ty = static_cast<std::uint32_t>(tileId) / au;
    const float du = 1.0F / static_cast<float>(au);
    const float dv = 1.0F / static_cast<float>(av);
    return {static_cast<float>(tx) * du, static_cast<float>(ty) * dv, static_cast<float>(tx + 1U) * du,
            static_cast<float>(ty + 1U) * dv};
}

void ConfigureTileset(Afire::Tileset& tileset) {
    tileset.Definition(TilemapShowcase2DDemo::kTileGrassPaint).autotileGroup = 1;
    tileset.Definition(TilemapShowcase2DDemo::kTileGrassPaint).collisionShape = TileCollisionShape::None;

    tileset.Definition(TilemapShowcase2DDemo::kTileGrassEdge).autotileGroup = 1;
    tileset.Definition(TilemapShowcase2DDemo::kTileGrassEdge).collisionShape = TileCollisionShape::None;

    tileset.Definition(TilemapShowcase2DDemo::kTileWall).collisionShape = TileCollisionShape::FullCell;
    tileset.Definition(TilemapShowcase2DDemo::kTileWall).flags = TileDefinitionFlags::BlocksPathfinding;

    tileset.Definition(TilemapShowcase2DDemo::kTileWaterA).collisionShape = TileCollisionShape::None;
    tileset.Definition(TilemapShowcase2DDemo::kTileWaterA).flags = TileDefinitionFlags::BlocksPathfinding;
    tileset.Definition(TilemapShowcase2DDemo::kTileWaterB).collisionShape = TileCollisionShape::None;
    tileset.Definition(TilemapShowcase2DDemo::kTileWaterB).flags = TileDefinitionFlags::BlocksPathfinding;

    tileset.Definition(TilemapShowcase2DDemo::kTileProp).collisionShape = TileCollisionShape::None;

    TileAnimationClip waterClip{};
    waterClip.loop = true;
    TileAnimationFrame f0{};
    f0.tileId = TilemapShowcase2DDemo::kTileWaterA;
    f0.durationSeconds = 0.35F;
    TileAnimationFrame f1{};
    f1.tileId = TilemapShowcase2DDemo::kTileWaterB;
    f1.durationSeconds = 0.35F;
    waterClip.frames.PushBack(f0);
    waterClip.frames.PushBack(f1);
    tileset.GetAnimationClips().PushBack(waterClip);
    tileset.Definition(TilemapShowcase2DDemo::kTileWaterA).animationClipIndex = 0;

    TileAutotileRuleSet& grass = tileset.GetOrCreateAutotileRuleSet(1);
    for (std::uint8_t mask = 0; mask < 16; ++mask) {
        grass.SetVariant(mask, TilemapShowcase2DDemo::kTileGrassPaint);
    }
    grass.SetVariant(0, TilemapShowcase2DDemo::kTileGrassEdge);
    grass.SetVariant(1, TilemapShowcase2DDemo::kTileGrassEdge);
    grass.SetVariant(2, TilemapShowcase2DDemo::kTileGrassEdge);
    grass.SetVariant(4, TilemapShowcase2DDemo::kTileGrassEdge);
    grass.SetVariant(8, TilemapShowcase2DDemo::kTileGrassEdge);
    grass.SetVariant(15, TilemapShowcase2DDemo::kTileGrassPaint);
}

struct ShowcaseSpawnContext {
    SharedPtr<Texture2D> atlas{};
};

ShowcaseSpawnContext g_showcaseSpawn{};

GameObject* SpawnShowcaseChest(
        GameWorld& world,
        GameObject& /*mapOwner*/,
        const TilemapObjectMarker& marker,
        const TilemapGridFrame& frame) {
    if (!g_showcaseSpawn.atlas) {
        return nullptr;
    }
    GameObject* chest = world.Entities().Create();
    chest->GetName() = marker.name.IsEmpty() ? Utf8String("Chest") : marker.name;
    const Vector3 pos = TilemapObjectQuery{}.MarkerWorldPosition(marker, frame);
    if (TransformComponent* tr = chest->AddComponent<TransformComponent>()) {
        tr->SetTranslation({pos.x, pos.y, 0.09F});
        tr->SetUniformScale(TilemapShowcase2DDemo::kTileWorld * 0.75F);
    }
    chest->AddComponent<SpriteComponent>(
            g_showcaseSpawn.atlas,
            Vector4{1.0F, 0.92F, 0.45F, 1.0F},
            TileUv(TilemapShowcase2DDemo::kTileProp),
            48);
    return chest;
}

void RegisterShowcaseSpawnHandlers() {
    TilemapObjectSpawnRegistry::Default().Register("chest", &SpawnShowcaseChest);
}

void UnregisterShowcaseSpawnHandlers() {
    TilemapObjectSpawnRegistry::Default().Unregister("chest");
}

[[nodiscard]] Utf8String ResolveSampleTmxPath() noexcept {
    static const char* kRelative = "sprites/kenney_tiny-dungeon/Tiled/sampleMap.tmx";
    return ResolveTilemapAssetPath(kRelative);
}

void PlacePlayerOnFirstWalkableCell(
        const Afire::TilemapGameplayGridComponent& gameplayGrid,
        Afire::Vector2& inOutPlayerPos) {
    const Afire::TilemapGameplayGrid& walk = gameplayGrid.GetGrid();
    const Afire::TilemapGridFrame& frame = gameplayGrid.GetGridFrame();
    for (std::int32_t y = 0; y < walk.Height(); ++y) {
        for (std::int32_t x = 0; x < walk.Width(); ++x) {
            if (!walk.IsWalkable(x, y)) {
                continue;
            }
            inOutPlayerPos = frame.CellCenterToWorldXY({x, y});
            return;
        }
    }
}

}  // namespace Detail

void TilemapShowcase2DDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context) {
    roots.Clear();
    atlasTex = Detail::MakeShowcaseAtlas();
    w.Assets().RegisterTexture(atlasTex, "afire/tilemap_showcase/atlas");

    boardGo = w.Entities().Create();
    boardGo->GetName() = Afire::Utf8String("TilemapShowcaseBoard");
    boardGo->AddComponent<Afire::TransformComponent>();
    tilemap = boardGo->AddComponent<Afire::TilemapComponent>(
            atlasTex,
            static_cast<std::uint32_t>(kCols),
            static_cast<std::uint32_t>(kRows),
            4,
            4,
            kTileWorld,
            0);
    Detail::ConfigureTileset(*tilemap->GetTileset());

    static_cast<void>(tilemap->AddLayer("Water"));
    static_cast<void>(tilemap->AddLayer("Props"));
    tilemap->GetLayer(1).orderInLayerOffset = 8;
    tilemap->GetLayer(1).contributeCollision = false;
    tilemap->GetLayer(2).orderInLayerOffset = 16;
    tilemap->GetLayer(2).contributeCollision = false;
    tilemap->GetLayer(2).contributeGameplayGrid = false;
    tilemap->GetLayer(2).sortMode = TilemapLayerSortMode::WorldY;

    boardGo->AddComponent<Afire::TilemapTileAnimatorComponent>();
    auto* autotile = boardGo->AddComponent<Afire::TilemapAutotileComponent>();
    autotile->SetLayerIndex(0);

    gameplayGrid = boardGo->AddComponent<Afire::TilemapGameplayGridComponent>();
    gameplayGrid->SetWalkRule(TilemapGameplayWalkRule::DefinitionAndFlags);
    gameplayGrid->SetAutoRebake(true);

    auto* objectLayer = boardGo->AddComponent<Afire::TilemapObjectLayerComponent>();
    const std::uint32_t objectLayerIndex = objectLayer->AddObjectLayer("GameplayObjects");

    if (auto* gizmo = boardGo->AddComponent<Afire::TilemapObjectGizmoComponent>()) {
        gizmo->SetGizmoTexture(atlasTex);
        gizmo->SetGizmoUvRect(Detail::TileUv(kTilePlayerIcon));
        gizmo->SetGizmoTint(Afire::Vector4{0.92F, 0.35F, 0.95F, 0.82F});
    }

    Detail::g_showcaseSpawn.atlas = atlasTex;
    Detail::RegisterShowcaseSpawnHandlers();

    boardGo->AddComponent<Afire::TilemapCollider2DComponent>();
    roots.PushBack(boardGo);

    playerGo = w.Entities().Create();
    playerGo->GetName() = Afire::Utf8String("TilemapShowcasePlayer");
    {
        Afire::TransformComponent* tr = playerGo->AddComponent<Afire::TransformComponent>();
        tr->SetTranslation({playerPos.x, playerPos.y, 0.08F});
        tr->SetUniformScale(kTileWorld * 0.85F);
    }
    playerGo->AddComponent<Afire::SpriteComponent>(
            atlasTex, Afire::Vector4{1, 1, 1, 1}, Detail::TileUv(kTilePlayerIcon), 50);
    roots.PushBack(playerGo);

    pathMarkers.Reserve(48);
    for (int i = 0; i < 48; ++i) {
        Afire::GameObject* m = w.Entities().Create();
        m->GetName() = Afire::Utf8String("PathMarker");
        m->AddComponent<Afire::TransformComponent>()->SetTranslation({-50.0F, -50.0F, 0.0F});
        m->AddComponent<Afire::SpriteComponent>(
                atlasTex,
                Afire::Vector4{0.95F, 0.9F, 0.35F, 0.55F},
                Detail::TileUv(kTilePlayerIcon),
                40);
        pathMarkers.PushBack(m);
        roots.PushBack(m);
    }

    hudGo = w.Entities().Create();
    hudGo->GetName() = Afire::Utf8String("TilemapShowcaseHud");
    hudText = hudGo->AddComponent<Afire::TextOverlayComponent>();
    hudText->SetScreenPosition(Afire::DemoHud::kScreenMargin, Afire::DemoHud::kScreenMargin);
    DemoHud::Apply(*hudText, false);
    hudText->SetVisible(false);
    roots.PushBack(hudGo);

    camera.position = {static_cast<float>(kCols) * 0.5F * kTileWorld, static_cast<float>(kRows) * 0.5F * kTileWorld, 0.0F};
    camera.halfExtentY = static_cast<float>(kRows) * 0.55F * kTileWorld;

    BuildLevel();
    EnsureEditSessionAttached(w);
    if (objectLayer != nullptr) {
        BuildObjectMarkers(*objectLayer, objectLayerIndex);
        boardGo->AddComponent<Afire::TilemapObjectSpawnComponent>();
        if (auto* gizmo = boardGo->GetComponent<Afire::TilemapObjectGizmoComponent>()) {
            gizmo->RebuildVisuals(*boardGo, w);
        }
    }
    pathTarget = playerPos;
    context.GetInput().SetCursorCaptured(false);
    sceneManager = Afire::MakeUnique<Afire::SceneManager>(w);
    levelLoadSession = Afire::MakeUnique<Afire::SceneLoadSession>(*sceneManager);
}

namespace {

Afire::GameObject* FindTilemapBoard(Afire::GameWorld& world, const Afire::SceneInstanceId instanceId) noexcept
{
    Afire::GameObject* found = nullptr;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (found != nullptr || object == nullptr || object->GetSceneInstanceId() != instanceId) {
            return;
        }
        if (object->GetComponent<Afire::TilemapComponent>() != nullptr) {
            found = object;
        }
    });
    return found;
}

}  // namespace

void TilemapShowcase2DDemo::LoadLevelSceneFromFile(Afire::GameWorld& w)
{
    if (levelLoadSession == nullptr) {
        tmxStatus = Utf8String("Scene load session not initialized.");
        return;
    }

    const Utf8String path = ScenePathResolver::BuildRuntimePath("scenes", "platformer_level.afirescene");
    if (!ScenePathResolver::FileExists(path.CStr())) {
        tmxStatus = Utf8String("platformer_level.afirescene not found (build assets/scenes/).");
        return;
    }

    if (boardGo != nullptr) {
        for (std::size_t i = 0; i < roots.GetSize(); ++i) {
            if (roots[i] == boardGo) {
                roots.RemoveAt(i);
                break;
            }
        }
        w.DestroyGameObject(boardGo);
        boardGo = nullptr;
        tilemap = nullptr;
        gameplayGrid = nullptr;
    }

    if (levelSceneId != Afire::kInvalidSceneInstanceId && sceneManager) {
        sceneManager->UnloadScene(levelSceneId);
        levelSceneId = Afire::kInvalidSceneInstanceId;
    }

    SceneLevelLoader loader(*levelLoadSession);
    const SceneLevelLoadResult result = loader.Load(w, path.CStr(), &FindTilemapBoard, "Player");
    if (!result.success || result.primaryEntity == nullptr) {
        tmxStatus = result.message.IsEmpty() ? Utf8String("Failed to load platformer_level.afirescene.") : result.message;
        return;
    }

    levelSceneId = result.instanceId;
    boardGo = result.primaryEntity;
    roots.PushBack(boardGo);
    tilemap = boardGo->GetComponent<Afire::TilemapComponent>();
    gameplayGrid = boardGo->GetComponent<Afire::TilemapGameplayGridComponent>();
    if (gameplayGrid == nullptr) {
        gameplayGrid = boardGo->AddComponent<Afire::TilemapGameplayGridComponent>();
        gameplayGrid->SetWalkRule(Afire::TilemapGameplayWalkRule::DefinitionAndFlags);
        gameplayGrid->SetAutoRebake(true);
    }
    if (boardGo->GetComponent<Afire::TilemapCollider2DComponent>() == nullptr) {
        boardGo->AddComponent<Afire::TilemapCollider2DComponent>();
    }

    if (result.spawnPose.found) {
        playerPos = {result.spawnPose.position.x, result.spawnPose.position.y};
    } else if (gameplayGrid != nullptr) {
        gameplayGrid->RequestRebake();
        gameplayGrid->RebakeIfNeeded(*boardGo);
        Detail::PlacePlayerOnFirstWalkableCell(*gameplayGrid, playerPos);
    }

    const float cell = tilemap != nullptr ? tilemap->GetTileWorldSize() : kTileWorld;
    const float mw = static_cast<float>(tilemap != nullptr ? tilemap->GetMapWidth() : kCols);
    const float mh = static_cast<float>(tilemap != nullptr ? tilemap->GetMapHeight() : kRows);
    camera.position = {mw * 0.5F * cell, mh * 0.5F * cell, 0.0F};
    camera.halfExtentY = mh * 0.55F * cell;

    if (playerGo != nullptr) {
        if (Afire::TransformComponent* tr = playerGo->GetComponent<Afire::TransformComponent>()) {
            tr->SetTranslation({playerPos.x, playerPos.y, 0.08F});
        }
    }
    pathTarget = playerPos;
    pathCells.Clear();
    pathStep = 0;
    ClearPathMarkers();
    tmxStatus = Utf8String("Loaded scenes/platformer_level.afirescene");
}

void TilemapShowcase2DDemo::EnsureEditSessionAttached(Afire::GameWorld& world) {
    if (boardGo == nullptr || tilemap == nullptr) {
        return;
    }
    if (!editSessionAttached) {
        Afire::TilemapEditSessionOptions options{};
        options.activeLayerIndex = 0U;
        options.autoRebakePolicy = Afire::TilemapEditAutoRebakePolicy::AfterGestureOnly;
        options.validateAfterCommit = true;
        options.derivedRebakeOptions.gameplayGrid = true;
        options.derivedRebakeOptions.autotile = true;
        if (editSession.Attach(*boardGo, options)) {
            editSession.SetDerivedRebakeContext(&world, nullptr);
            editSessionAttached = true;
        }
    }
}

void TilemapShowcase2DDemo::Unload(Afire::GameWorld& w) {
    editSession.Detach();
    editSessionAttached = false;
    Detail::UnregisterShowcaseSpawnHandlers();
    Detail::g_showcaseSpawn.atlas.Reset();
    if (sceneManager && levelSceneId != Afire::kInvalidSceneInstanceId) {
        sceneManager->UnloadScene(levelSceneId);
        levelSceneId = Afire::kInvalidSceneInstanceId;
    }
    sceneManager.Reset();
    levelLoadSession.Reset();
    for (std::size_t i = 0; i < roots.GetSize(); ++i) {
        if (roots[i] != nullptr) {
            w.DestroyGameObject(roots[i]);
        }
    }
    roots.Clear();
    pathMarkers.Clear();
    atlasTex.Reset();
    boardGo = nullptr;
    tilemap = nullptr;
    gameplayGrid = nullptr;
    playerGo = nullptr;
    hudGo = nullptr;
    hudText = nullptr;
    pathCells.Clear();
    pathStep = 0;
}

void TilemapShowcase2DDemo::RestoreProceduralTilemap() {
    if (tilemap == nullptr || !atlasTex) {
        return;
    }

    tilemap->Resize(static_cast<std::uint32_t>(kCols), static_cast<std::uint32_t>(kRows));
    tilemap->SetTileWorldSize(kTileWorld);

    SharedPtr<Tileset> showcaseTileset = CreateTilesetFromAtlas(atlasTex, 4U, 4U);
    Detail::ConfigureTileset(*showcaseTileset);
    tilemap->SetTileset(showcaseTileset);

    while (tilemap->GetLayerCount() > 3U) {
        tilemap->RemoveLayer(tilemap->GetLayerCount() - 1U);
    }
    while (tilemap->GetLayerCount() < 3U) {
        const char* layerName = tilemap->GetLayerCount() == 1U ? "Water" : "Props";
        static_cast<void>(tilemap->AddLayer(layerName));
    }

    TilemapLayer& terrain = tilemap->GetLayer(0U);
    terrain.name = Utf8String("Terrain");
    terrain.visible = true;
    terrain.orderInLayerOffset = 0;
    terrain.contributeCollision = true;
    terrain.contributeGameplayGrid = true;
    terrain.sortMode = TilemapLayerSortMode::GridOrder;

    TilemapLayer& water = tilemap->GetLayer(1U);
    water.name = Utf8String("Water");
    water.visible = true;
    water.orderInLayerOffset = 8;
    water.contributeCollision = false;
    water.contributeGameplayGrid = true;
    water.sortMode = TilemapLayerSortMode::GridOrder;

    TilemapLayer& props = tilemap->GetLayer(2U);
    props.name = Utf8String("Props");
    props.visible = true;
    props.orderInLayerOffset = 16;
    props.contributeCollision = false;
    props.contributeGameplayGrid = false;
    props.sortMode = TilemapLayerSortMode::WorldY;

    if (boardGo != nullptr) {
        if (auto* source = boardGo->GetComponent<TilemapMapSourceComponent>()) {
            source->SetHotReload(false);
            source->SetTmxPath("");
            source->SetAfireMapPath("");
        }
        if (auto* gizmo = boardGo->GetComponent<TilemapObjectGizmoComponent>()) {
            gizmo->SetGizmoTexture(atlasTex);
            gizmo->SetGizmoUvRect(Detail::TileUv(kTilePlayerIcon));
        }
    }

    tmxStatus.Clear();
    camera.position = {static_cast<float>(kCols) * 0.5F * kTileWorld, static_cast<float>(kRows) * 0.5F * kTileWorld,
            0.0F};
    camera.halfExtentY = static_cast<float>(kRows) * 0.55F * kTileWorld;
}

void TilemapShowcase2DDemo::BuildLevel() {
    if (tilemap == nullptr || boardGo == nullptr) {
        return;
    }
    RestoreProceduralTilemap();
    for (int y = 0; y < kRows; ++y) {
        for (int x = 0; x < kCols; ++x) {
            const bool border = x == 0 || y == 0 || x == kCols - 1 || y == kRows - 1;
            tilemap->SetPaintTile(0, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y),
                    border ? kTileWall : kTileGrassPaint);
            tilemap->SetTileCell(1, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), TileCell::Empty());
            tilemap->SetTileCell(2, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), TileCell::Empty());
        }
    }

    const auto pond = [&](int cx, int cy, int rw, int rh) {
        for (int y = cy; y < cy + rh; ++y) {
            for (int x = cx; x < cx + rw; ++x) {
                if (x <= 0 || y <= 0 || x >= kCols - 1 || y >= kRows - 1) {
                    continue;
                }
                TileCell cell = TileCell::FromTileId(kTileWaterA);
                cell.paintTileId = kTileWaterA;
                tilemap->SetTileCell(1, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), cell);
            }
        }
    };
    pond(8, 4, 5, 3);
    pond(14, 8, 4, 4);

    const auto prop = [&](int x, int y) {
        if (x <= 0 || y <= 0 || x >= kCols - 1 || y >= kRows - 1) {
            return;
        }
        TileCell cell = TileCell::FromTileId(kTileProp);
        cell.paintTileId = kTileProp;
        tilemap->SetTileCell(2, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), cell);
    };
    prop(5, 6);
    prop(6, 9);
    prop(17, 5);
    prop(18, 10);
    prop(11, 11);

    if (Afire::TilemapAutotileComponent* autotile = boardGo->GetComponent<Afire::TilemapAutotileComponent>()) {
        autotile->RequestRebuild();
        autotile->RebuildIfNeeded(*boardGo);
    }
    if (gameplayGrid != nullptr) {
        gameplayGrid->RequestRebake();
        gameplayGrid->RebakeIfNeeded(*boardGo);
    }
}

void TilemapShowcase2DDemo::BuildObjectMarkers(
        Afire::TilemapObjectLayerComponent& objects,
        const std::uint32_t layerIndex) {
    objects.ClearMarkers(layerIndex);

    TilemapObjectMarker quest{};
    quest.name = Utf8String("QuestMarker");
    quest.typeId = Utf8String("quest");
    quest.cellX = 16;
    quest.cellY = 3;
    quest.mode = TilemapObjectMarkerMode::GizmoOnly;
    static_cast<void>(objects.AddMarker(layerIndex, quest));

    TilemapObjectMarker chest{};
    chest.name = Utf8String("LootChest");
    chest.typeId = Utf8String("chest");
    chest.cellX = 10;
    chest.cellY = 10;
    static_cast<void>(objects.AddMarker(layerIndex, chest));

    TilemapObjectMarker chest2 = chest;
    chest2.name = Utf8String("LootChestEast");
    chest2.cellX = 19;
    chest2.cellY = 7;
    static_cast<void>(objects.AddMarker(layerIndex, chest2));
}

void TilemapShowcase2DDemo::ClearPathMarkers() {
    for (std::size_t i = 0; i < pathMarkers.GetSize(); ++i) {
        if (pathMarkers[i] == nullptr) {
            continue;
        }
        if (Afire::TransformComponent* tr = pathMarkers[i]->GetComponent<Afire::TransformComponent>()) {
            tr->SetTranslation({-50.0F, -50.0F, 0.0F});
        }
    }
}

void TilemapShowcase2DDemo::ShowPath(const Array<GridPathfinder::Cell>& cells) {
    ClearPathMarkers();
    const TilemapGridFrame& frame =
            gameplayGrid != nullptr ? gameplayGrid->GetGridFrame() : TilemapGridFrame{};
    const float cellWorld = tilemap != nullptr ? tilemap->GetTileWorldSize() : kTileWorld;
    for (std::size_t i = 0; i < cells.GetSize() && i < pathMarkers.GetSize(); ++i) {
        const Vector2 wp = frame.CellCenterToWorldXY(cells[i]);
        if (Afire::TransformComponent* tr = pathMarkers[i]->GetComponent<Afire::TransformComponent>()) {
            tr->SetTranslation({wp.x, wp.y, 0.04F});
            tr->SetUniformScale(cellWorld * 0.35F);
        }
    }
}

bool TilemapShowcase2DDemo::PickCell(
        Afire::IEngineContext& context,
        const float mx,
        const float my,
        int& outX,
        int& outY) const {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    if (fbW <= 0 || fbH <= 0 || gameplayGrid == nullptr) {
        return false;
    }
    const Afire::Matrix4 vp = camera.ViewProjection(static_cast<float>(fbW), static_cast<float>(fbH));
    Afire::Matrix4 invVp{};
    if (!vp.TryInvert(invVp)) {
        return false;
    }
    Afire::Vector3 ro{};
    Afire::Vector3 rd{};
    if (!TerrainScreenToWorldRay(fbW, fbH, mx, my, invVp, ro, rd)) {
        return false;
    }
    if (std::fabs(rd.z) < 1.0e-5F) {
        return false;
    }
    const float t = -ro.z / rd.z;
    const Afire::Vector2 world{ro.x + rd.x * t, ro.y + rd.y * t};
    const GridPathfinder::Cell cell = gameplayGrid->GetGridFrame().WorldXYToCell(world);
    if (!gameplayGrid->GetGridFrame().IsCellInBounds(cell)) {
        return false;
    }
    outX = cell.x;
    outY = cell.y;
    return true;
}

void TilemapShowcase2DDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context) {
    Afire::IInput& in = context.GetInput();
    const float dt = timing.deltaTimeSeconds;

    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);

    if (in.IsKeyPressedThisFrame(GLFW_KEY_O) && boardGo != nullptr) {
        LoadLevelSceneFromFile(boardGo->GetWorld());
    }

    if (in.IsKeyPressedThisFrame(GLFW_KEY_L)) {
        if (boardGo != nullptr) {
            const Utf8String tmxPath = Detail::ResolveSampleTmxPath();
            if (tmxPath.IsEmpty()) {
                tmxStatus = Utf8String("TMX not found (Kenney sampleMap under assets/)");
            } else {
                TilemapMapSourceComponent* source = boardGo->GetComponent<TilemapMapSourceComponent>();
                if (source == nullptr) {
                    source = boardGo->AddComponent<TilemapMapSourceComponent>();
                    source->SetImportOnAttach(false);
                }
                source->SetTmxPath(tmxPath.CStr());
                source->SetAfireMapPath("");
                source->SetPixelsPerWorldUnit(16.0F);
                source->SetHotReload(true);
                if (source->ImportNow(*boardGo, boardGo->GetWorld())) {
                    editSession.Detach();
                    editSessionAttached = false;
                    if (!source->GetLastValidationSummary().IsEmpty()) {
                        tmxStatus = source->GetLastValidationSummary();
                    }
                    tilemap = boardGo->GetComponent<TilemapComponent>();
                    if (auto* autotile = boardGo->GetComponent<TilemapAutotileComponent>()) {
                        autotile->SetRebuildOnUpdate(false);
                    }
                    if (auto* gizmo = boardGo->GetComponent<TilemapObjectGizmoComponent>()) {
                        if (tilemap != nullptr && tilemap->GetAtlas()) {
                            gizmo->SetGizmoTexture(tilemap->GetAtlas());
                        }
                    }
                    if (gameplayGrid != nullptr) {
                        gameplayGrid->RequestRebake();
                        gameplayGrid->RebakeIfNeeded(*boardGo);
                        Detail::PlacePlayerOnFirstWalkableCell(*gameplayGrid, playerPos);
                    } else {
                        const float cell = tilemap != nullptr ? tilemap->GetTileWorldSize() : kTileWorld;
                        playerPos = {cell * 2.0F, cell * 2.0F};
                    }
                    {
                        const float cell = tilemap != nullptr ? tilemap->GetTileWorldSize() : kTileWorld;
                        const float mw = static_cast<float>(tilemap != nullptr ? tilemap->GetMapWidth() : kCols);
                        const float mh = static_cast<float>(tilemap != nullptr ? tilemap->GetMapHeight() : kRows);
                        camera.position = {mw * 0.5F * cell, mh * 0.5F * cell, 0.0F};
                        camera.halfExtentY = mh * 0.55F * cell;
                    }
                    if (playerGo != nullptr) {
                        if (Afire::TransformComponent* tr = playerGo->GetComponent<Afire::TransformComponent>()) {
                            tr->SetTranslation({playerPos.x, playerPos.y, 0.08F});
                        }
                    }
                    pathCells.Clear();
                    pathStep = 0;
                    ClearPathMarkers();
                    tmxStatus = Utf8String("Loaded ");
                    tmxStatus.AppendUtf8(tmxPath.CStr());
                } else {
                    tmxStatus = source->GetLastError();
                    if (tmxStatus.IsEmpty()) {
                        tmxStatus = Utf8String("TMX import failed");
                    }
                }
            }
        }
    }

    if (in.IsKeyPressedThisFrame(GLFW_KEY_R)) {
        playerPos = {3.5F, 3.5F};
        pathCells.Clear();
        pathStep = 0;
        ClearPathMarkers();
        BuildLevel();
        if (boardGo != nullptr) {
            Afire::GameWorld& world = boardGo->GetWorld();
            editSession.Detach();
            editSessionAttached = false;
            EnsureEditSessionAttached(world);
            if (auto* autotile = boardGo->GetComponent<Afire::TilemapAutotileComponent>()) {
                autotile->SetRebuildOnUpdate(true);
                autotile->RequestRebuild();
            }
            if (auto* objectLayer = boardGo->GetComponent<Afire::TilemapObjectLayerComponent>()) {
                BuildObjectMarkers(*objectLayer, 0);
            }
            if (auto* spawn = boardGo->GetComponent<Afire::TilemapObjectSpawnComponent>()) {
                spawn->RespawnAll(*boardGo, world);
            }
            if (auto* gizmo = boardGo->GetComponent<Afire::TilemapObjectGizmoComponent>()) {
                gizmo->RebuildVisuals(*boardGo, world);
            }
        }
    }

    if (boardGo != nullptr && in.IsMouseButtonPressedThisFrame(GLFW_MOUSE_BUTTON_RIGHT) && gameplayGrid != nullptr) {
        float mx = 0.0F;
        float my = 0.0F;
        in.GetCursorFramebufferPixels(mx, my, fbW, fbH);
        int gx = 0;
        int gy = 0;
        if (PickCell(context, mx, my, gx, gy)) {
            EnsureEditSessionAttached(boardGo->GetWorld());
            Afire::TilemapBrush brush{};
            brush.mode = Afire::TilemapBrush::Mode::Single;
            brush.single = Afire::TileCell::FromTileId(kTileWall);
            editSession.SetBrush(brush);
            editSession.BeginGesture();
            static_cast<void>(editSession.PaintCell(static_cast<std::uint32_t>(gx), static_cast<std::uint32_t>(gy)));
            editSession.EndGesture();
            if (!editSession.GetLastValidationSummary().IsEmpty()) {
                tmxStatus = editSession.GetLastValidationSummary();
            }
        }
    }

    if (in.IsKeyPressedThisFrame(GLFW_KEY_U) && boardGo != nullptr) {
        EnsureEditSessionAttached(boardGo->GetWorld());
        const Afire::TilemapEditValidator validator{};
        const Afire::TilemapEditValidationReport report = validator.ValidateFromOwner(*boardGo);
        tmxStatus = report.IsClean() ? Utf8String("Validation: OK") : report.FormatSummary();
    }

    if (in.IsKeyDown(GLFW_KEY_LEFT_SHIFT) && in.IsKeyPressedThisFrame(GLFW_KEY_S) && boardGo != nullptr) {
        EnsureEditSessionAttached(boardGo->GetWorld());
        Afire::TilemapAfireMapExporter exporter{};
        Afire::TilemapAfireMapExporter::Options exportOptions{};
        exportOptions.blockSaveWhenInvalid = false;
        const Afire::TilemapAfireMapExporter::Result saved =
                exporter.Save(*boardGo, "afire/tilemap_showcase_edited.afiremap", exportOptions);
        if (saved.IsSuccess()) {
            tmxStatus = Utf8String("Saved afire/tilemap_showcase_edited.afiremap");
            if (!saved.GetValidationReport().IsClean()) {
                tmxStatus.AppendUtf8(" (with validation notes)");
            }
        } else {
            tmxStatus = saved.GetErrorMessage();
        }
    }

    if (in.IsMouseButtonPressedThisFrame(GLFW_MOUSE_BUTTON_LEFT) && gameplayGrid != nullptr) {
        float mx = 0.0F;
        float my = 0.0F;
        in.GetCursorFramebufferPixels(mx, my, fbW, fbH);
        int gx = 0;
        int gy = 0;
        if (PickCell(context, mx, my, gx, gy)) {
            const TilemapGridFrame& frame = gameplayGrid->GetGridFrame();
            GridPathfinder::Cell start = frame.WorldXYToCell(playerPos);
            GridPathfinder::Cell goal{};
            goal.x = gx;
            goal.y = gy;
            Array<GridPathfinder::Cell> cells{};
            if (GridPathfinder::FindPath4(gameplayGrid->GetWalkability(), start, goal, cells)) {
                pathCells = cells;
                pathStep = pathCells.GetSize() > 1 ? 1 : 0;
                pathTarget = frame.CellCenterToWorldXY(goal);
                ShowPath(pathCells);
            }
        }
    }

    if (!pathCells.IsEmpty() && pathStep < pathCells.GetSize() && gameplayGrid != nullptr) {
        const Vector2 waypoint = gameplayGrid->GetGridFrame().CellCenterToWorldXY(pathCells[pathStep]);
        Afire::Vector2 delta{waypoint.x - playerPos.x, waypoint.y - playerPos.y};
        const float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (dist < 0.05F) {
            playerPos = waypoint;
            ++pathStep;
        } else {
            const float step = moveSpeed * dt;
            const float t = std::min(1.0F, step / std::max(dist, 1.0e-4F));
            playerPos.x += delta.x * t;
            playerPos.y += delta.y * t;
        }
    }

    if (playerGo != nullptr) {
        if (Afire::TransformComponent* tr = playerGo->GetComponent<Afire::TransformComponent>()) {
            tr->SetTranslation({playerPos.x, playerPos.y, 0.08F});
        }
    }

    if (hudText != nullptr) {
        DemoHud::SyncHelpOverlayVisibility(*hudText);
        if (hudText->IsVisible()) {
            Utf8String hud{};
            hud.AppendUtf8("Tilemap showcase — layers, animation, autotile, path grid, object markers\n");
            hud.AppendUtf8(
                    "Left-click: pathfind   Right-click: paint wall (edit session)   U: validate   Shift+S: save .afiremap\n");
            hud.AppendUtf8("R: reset   L: load Kenney sampleMap.tmx   O: load platformer_level.afirescene\n");
            if (!tmxStatus.IsEmpty()) {
                hud.AppendUtf8(tmxStatus.CStr());
                hud.AppendUtf8("\n");
            }
            hud.AppendUtf8("Magenta gizmo = quest marker. Gold = spawned chests.");
            hudText->SetText(hud);
        }
    }
}

void TilemapShowcase2DDemo::Render(
        Afire::Scene& /*scene*/,
        Afire::GameWorld& world,
        Afire::IEngineContext& context) {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    if (fbW <= 0) {
        fbW = 1;
    }
    if (fbH <= 0) {
        fbH = 1;
    }
    const Afire::Matrix4 viewProj = camera.ViewProjection(static_cast<float>(fbW), static_cast<float>(fbH));
    Afire::Vector3 pr{};
    Afire::Vector3 pu{};
    camera.BillboardBasisWorld(pr, pu);
    Afire::LitSceneSubmitOptions litOptions{};
    litOptions.WithDirectionalLight(
                    Afire::Vector3{0.42F, 0.78F, 0.38F}.Normalized(),
                    Afire::Vector3{0.94F, 0.97F, 1.0F},
                    0.75F)
            .WithAmbient(Afire::Vector3{0.06F, 0.09F, 0.12F})
            .WithParticles(false, pr, pu)
            .WithSpriteSortMode(SceneSpriteSortMode::SortOrderThenWorldY);
    world.Rendering().SubmitLit(context, viewProj, camera.position, litOptions);
}

}  // namespace Afire
