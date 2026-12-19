#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/lighting/PointLightComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/core/load/SceneInstanceTracker.hpp"
#include "afire/scene/core/load/SceneLoadSession.hpp"
#include "afire/scene/core/load/SceneManager.hpp"
#include "afire/scene/editor/SceneEditorAssetBrowser.hpp"
#include "afire/scene/editor/SceneEditorAssetCatalog.hpp"
#include "afire/scene/editor/SceneEditorCameraController.hpp"
#include "afire/scene/editor/SceneEditorContentModel.hpp"
#include "afire/scene/editor/SceneEditorPlaySession.hpp"
#include "afire/scene/editor/GltfImportService.hpp"
#include "afire/scene/editor/ScenePlacementActions.hpp"
#include "afire/scene/editor/TransformGizmo.hpp"
#include "afire/scene/prefab/PrefabCatalog.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"

#include <cstdio>
#include <cstring>
#include <string>

namespace Afire {

/**
 * 3D scene editor demo wired through reusable scene-editor services:
 * content model, placement command registry, load session, and play-mode state.
 */
class SceneEditor3DDemo : private ISceneEditorAssetBrowserHost {
public:
    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);
    void Unload(Afire::GameWorld& w);
    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world);
    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);

private:
    void SetStatusMessage(const Afire::Utf8String& msg);
    void ClearPlaced(Afire::GameWorld& w);
    void ClearUserLights(Afire::GameWorld& w);
    void UnloadEditorSceneContent(Afire::GameWorld& w);

    [[nodiscard]] bool IsUserLight(Afire::GameObject* go) const noexcept;
    void ValidateLightEditTarget() noexcept;
    static void SyncLightGizmoEmissive(Afire::GameObject* go) noexcept;

    [[nodiscard]] Afire::GameObject* AddUserPointLightAt(
            Afire::GameWorld& w,
            const Afire::Vector3& pos,
            const Afire::Vector3& color,
            float intensity,
            float range);

    [[nodiscard]] bool TryPickEditorRay(
            Afire::Scene& scene,
            const Afire::Vector3& rayOrigin,
            const Afire::Vector3& rayDir,
            bool pickMeshes,
            bool pickLights,
            Afire::Vector3& outHit) noexcept;

    void SaveSceneToFile(Afire::GameWorld& w);
    void LoadSceneFromFile(Afire::GameWorld& w);
    void LoadSceneFromPath(Afire::GameWorld& w, const char* relativeScenePath);
    void PlacePrefabFromAsset(Afire::GameWorld& w, const SceneEditorAssetEntry& entry);

    void OnAssetBrowserPlacePrefab(const SceneEditorAssetEntry& entry) override;
    void OnAssetBrowserLoadScene(const SceneEditorAssetEntry& entry) override;
    void OnAssetBrowserImportGltf() override;
    void OnAssetBrowserRefreshCatalog() override;
    void FinalizeAsyncSceneLoad(Afire::GameWorld& w);
    void ReloadSceneForPlayMode(Afire::GameWorld& w);

    static void MaterialFilePath(char* out, std::size_t outSz) noexcept;
    void TrySaveSelectedMaterial(Afire::GameWorld& w);
    void TryLoadSelectedMaterial(Afire::GameWorld& w);

    void SetupContextMenuCanvas(Afire::GameWorld& w);
    void OpenSceneContextMenu(
            float menuX,
            float menuY,
            const Afire::Vector3& groundHit,
            Afire::GameObject* selection,
            Afire::GameWorld& world);

    void RemoveEditorSelection(Afire::GameWorld& w, Afire::GameObject* go) noexcept;
    void FocusCameraOnSelection() noexcept;
    void ResetEditorCamera() noexcept;
    [[nodiscard]] bool IsPointerInEditorViewport(float cursorX, int framebufferWidth) const noexcept;
    [[nodiscard]] float SelectionGizmoExtent(Afire::GameObject* go) const noexcept;
    [[nodiscard]] ScenePlacementContext MakePlacementContext(
            Afire::GameWorld& world,
            const Afire::Vector3& groundHit,
            Afire::GameObject* selection) noexcept;

    static void SetStatusFromPlacement(const char* message, void* userData) noexcept;
    static bool PlacementDeleteSelected(Afire::ScenePlacementContext& ctx);
    static bool PlacementSaveScene(Afire::ScenePlacementContext& ctx);
    static bool PlacementLoadScene(Afire::ScenePlacementContext& ctx);
    static bool PlacementDeleteAvailable(const Afire::ScenePlacementContext& ctx);
    static bool PlacementImportGltf(Afire::ScenePlacementContext& ctx);
    static void ReloadSceneForPlayModeStatic(Afire::GameWorld& world, void* userData) noexcept;

    SceneEditorContentModel contentModel{};
    SceneInstanceTracker instanceTracker{};
    PrefabCatalog prefabCatalog{};
    ScenePlacementActionRegistry placementActions{};
    SceneEditorPlaySession playSession{};
    GltfImportService gltfImportService{};
    SceneEditorCameraController cameraController{};
    TransformGizmo transformGizmo{};
    SceneEditorAssetCatalog assetCatalog{};
    SceneEditorAssetBrowser assetBrowser{};
    Afire::SharedPtr<Afire::Mesh> unitCubeAsset;
    Afire::SharedPtr<Afire::Mesh> groundAsset;
    Afire::GameObject* lightEditTarget = nullptr;
    DemoHelpHud helpHud{};
    Afire::GameObject* selectedObject = nullptr;
    Afire::GameObject* dragPlaced = nullptr;
    float dragPlaneY = 0.0F;
    float rmbDragDistSq = 0.0F;
    Afire::Vector3 lastGroundHit{};
    float selectionPulseTime = 0.0F;
    Afire::Utf8String statusMessage{};
    Afire::UniquePtr<Afire::SceneManager> sceneManager;
    Afire::UniquePtr<Afire::SceneLoadSession> loadSession;
    Afire::SceneInstanceId loadedSceneId = Afire::kInvalidSceneInstanceId;
    Afire::SceneDocument pendingLoadDocument{};
    bool sceneLoadInProgress = false;
    Afire::GameWorld* editorWorld = nullptr;
};

}  // namespace Afire
