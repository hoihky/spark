#include "afire/demo/SceneEditor3DDemo.hpp"
#include "afire/demo/SceneEditor3DDemo_detail.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"

#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/ecs/components/lighting/SpotLightComponent.hpp"
#include "afire/ui/runtime/EditorLayoutStore.hpp"
#include "afire/ui/runtime/UiContextMenu.hpp"
#include "afire/ui/runtime/UiScene.hpp"
#include "afire/scene/mesh/MeshRaycast.hpp"
#include "afire/scene/query/SceneRaycast.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"
#include "afire/scene/material/MaterialAsset.hpp"
#include "afire/scene/assets/ScenePathResolver.hpp"
#include "afire/scene/core/SceneEntityRole.hpp"
#include "afire/scene/assets/CachedAssetKind.hpp"
#include "afire/scene/assets/AssetLoadEvents.hpp"
#include "afire/scene/prefab/PrefabInstantiator.hpp"
#include "afire/config.hpp"

namespace Afire {

void SceneEditor3DDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context)
{
        selectedObject = nullptr;
        dragPlaced = nullptr;
        transformGizmo.EndDrag();
        cameraController.EndOrbitDrag();
        rmbDragDistSq = 0.0F;
        selectionPulseTime = 0.0F;
        lightEditTarget = nullptr;
        statusMessage.Clear();
        contentModel.ClearLists();
        instanceTracker.Clear();
        placementActions.Clear();
        prefabCatalog.Clear();
        unitCubeAsset.Reset();
        groundAsset.Reset();
        loadedSceneId = Afire::kInvalidSceneInstanceId;
        pendingLoadDocument = SceneDocument{};
        sceneLoadInProgress = false;
        loadSession.Reset();
        sceneManager.Reset();
        Afire::Ui::GetUiContextMenu().Close();

        unitCubeAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("SceneEditorUnitCube"));
        *unitCubeAsset = Afire::Mesh::CreateUnitCube();
        w.Assets().RegisterMesh(unitCubeAsset, "afire/scene_editor/unit_cube");

        groundAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("SceneEditorGround"));
        *groundAsset = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent);
        w.Assets().RegisterMesh(groundAsset, "afire/scene_editor/ground");

        Afire::GameObject* ground = w.Entities().Create();
        ground->GetName() = Afire::Utf8String("SceneEditorGround");
        ground->AddComponent<Afire::TransformComponent>();
        ground->AddComponent<Afire::MeshComponent>(
                groundAsset, Afire::SceneMeshSlot::GroundPlane, Afire::Vector3{0.48F, 0.52F, 0.55F});
        contentModel.TrackRoot(ground);

        Afire::GameObject* sun = w.Entities().Create();
        sun->GetName() = Afire::Utf8String("SceneEditorSun");
        Afire::TransformComponent* str = sun->AddComponent<Afire::TransformComponent>();
        str->SetTranslation({24.0F, 38.0F, 18.0F});
        const Afire::Vector3 sunDir = Afire::Vector3{0.35F, 0.82F, 0.38F}.Normalized();
        str->SetRotation(Afire::Quaternion::FromShortestArc(Afire::Vector3::UnitZ, sunDir));
        sun->AddComponent<Afire::DirectionalLightComponent>(Afire::Vector3{1.0F, 0.97F, 0.92F}, 0.92F);
        contentModel.TrackRoot(sun);

        SetupContextMenuCanvas(w);
        assetCatalog.Refresh();
        assetBrowser.Mount(w, assetCatalog, *this);

        helpHud.Mount(w, "Scene editor");
        helpHud.SetControlHints(
                "W/E/R gizmo · F focus · Home reset · asset panel left · RMB menu · I import · P play · Esc stop");

        sceneManager = Afire::MakeUnique<Afire::SceneManager>(w);
        loadSession = Afire::MakeUnique<Afire::SceneLoadSession>(*sceneManager);

        PrefabCatalog::RegisterDemoDefaults(prefabCatalog);
        ScenePlacementActionRegistry::RegisterDemoDefaults(placementActions);
        ScenePlacementActionRegistry::RegisterPrefabActions(placementActions, prefabCatalog);
        gltfImportService.Bind(&prefabCatalog, &placementActions);
        placementActions.Register(MakeLambdaPlacementAction(
                Utf8String("Import GLTF model..."), &SceneEditor3DDemo::PlacementImportGltf));
        placementActions.Register(MakeLambdaPlacementAction(
                Utf8String("Delete selected"), &SceneEditor3DDemo::PlacementDeleteSelected, &SceneEditor3DDemo::PlacementDeleteAvailable));
        placementActions.Register(
                MakeLambdaPlacementAction(Utf8String("Save scene"), &SceneEditor3DDemo::PlacementSaveScene));
        placementActions.Register(
                MakeLambdaPlacementAction(Utf8String("Load scene"), &SceneEditor3DDemo::PlacementLoadScene));

        context.GetInput().SetCursorCaptured(false);
        cameraController.ResetToDefault();
        transformGizmo.SetMode(TransformGizmoMode::Translate);

        const Utf8String arenaPath = ScenePathResolver::BuildRuntimePath("scenes", "arena.afirescene");
        if (ScenePathResolver::FileExists(arenaPath.CStr())) {
            LoadSceneFromFile(w);
        }
    }

void SceneEditor3DDemo::Unload(Afire::GameWorld& w)
{
        helpHud.Unmount(w);
        assetBrowser.Unmount(w);
        Afire::Ui::GetUiContextMenu().Close();
        if (sceneManager) {
            UnloadEditorSceneContent(w);
        }
        for (std::size_t i = 0; i < contentModel.GetRoots().GetSize(); ++i) {
            if (contentModel.GetRoots()[i] != nullptr) {
                w.DestroyGameObject(contentModel.GetRoots()[i]);
            }
        }
        contentModel.GetRoots().Clear();
        loadSession.Reset();
        sceneManager.Reset();
        lightEditTarget = nullptr;
        statusMessage.Clear();
        cameraController.EndOrbitDrag();
        transformGizmo.EndDrag();
        selectedObject = nullptr;
        unitCubeAsset.Reset();
        groundAsset.Reset();
        editorWorld = nullptr;
    }

void SceneEditor3DDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world)
{
        editorWorld = &world;
        if (sceneManager) {
            sceneManager->Pump();
            if (sceneLoadInProgress && loadedSceneId != Afire::kInvalidSceneInstanceId) {
                if (sceneManager->IsSceneReady(loadedSceneId)) {
                    FinalizeAsyncSceneLoad(world);
                    sceneLoadInProgress = false;
                } else if (sceneManager->HasSceneFailed(loadedSceneId)) {
                    sceneManager->UnloadScene(loadedSceneId);
                    loadedSceneId = Afire::kInvalidSceneInstanceId;
                    sceneLoadInProgress = false;
                    pendingLoadDocument = SceneDocument{};
                    SetStatusMessage(Afire::Utf8String("Scene load failed (missing assets?)."));
                }
            }
        }

        Afire::IInput& in = context.GetInput();
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        float mx = 0.0F;
        float my = 0.0F;
        in.GetCursorFramebufferPixels(mx, my, fbW, fbH);
        const bool inViewport = IsPointerInEditorViewport(mx, fbW);

        Afire::ProcessUiCanvasesInput(world, in, fbW, fbH);

        if (in.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
            in.SetCursorCaptured(!in.IsCursorCaptured());
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_W) && !playSession.IsActive()) {
            transformGizmo.SetMode(TransformGizmoMode::Translate);
            SetStatusMessage(Afire::Utf8String("Gizmo: Move (W/E/R to switch)."));
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_E) && !playSession.IsActive()) {
            transformGizmo.SetMode(TransformGizmoMode::Rotate);
            SetStatusMessage(Afire::Utf8String("Gizmo: Rotate (W/E/R to switch)."));
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_R) && !playSession.IsActive()) {
            transformGizmo.SetMode(TransformGizmoMode::Scale);
            SetStatusMessage(Afire::Utf8String("Gizmo: Scale (W/E/R to switch)."));
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_Q) && !playSession.IsActive()) {
            transformGizmo.CycleMode();
            SetStatusMessage(Afire::Utf8String(transformGizmo.GetInteractionHint()));
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_F) && !playSession.IsActive()) {
            FocusCameraOnSelection();
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_HOME) && !playSession.IsActive()) {
            ResetEditorCamera();
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_F9)) {
            TrySaveSelectedMaterial(world);
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_F10)) {
            TryLoadSelectedMaterial(world);
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_I) && !playSession.IsActive()) {
            ScenePlacementContext placementCtx = MakePlacementContext(world, lastGroundHit, selectedObject);
            const GltfImportService::ImportResult importResult =
                    gltfImportService.ImportFromFilePickerAndPlace(world, placementCtx);
            SetStatusMessage(importResult.message);
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_P) && !playSession.IsActive()) {
            SceneEditorPlaySession::Dependencies deps{
                    .loadSession = *loadSession,
                    .content = contentModel,
                    .instances = instanceTracker,
                    .camera = cameraController.camera,
                    .orbitPivot = cameraController.orbitPivot,
                    .orbitDistance = cameraController.orbitDistance,
                    .reloadScene = &SceneEditor3DDemo::ReloadSceneForPlayModeStatic,
                    .setStatus = &SceneEditor3DDemo::SetStatusFromPlacement,
                    .userData = this,
            };
            SaveSceneToFile(world);
            playSession.Enter(world, context, deps);
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_ESCAPE) && playSession.IsActive()) {
            SceneEditorPlaySession::Dependencies deps{
                    .loadSession = *loadSession,
                    .content = contentModel,
                    .instances = instanceTracker,
                    .camera = cameraController.camera,
                    .orbitPivot = cameraController.orbitPivot,
                    .orbitDistance = cameraController.orbitDistance,
                    .reloadScene = &SceneEditor3DDemo::ReloadSceneForPlayModeStatic,
                    .setStatus = &SceneEditor3DDemo::SetStatusFromPlacement,
                    .userData = this,
            };
            playSession.Exit(world, context, deps);
        }
        if (in.IsCursorCaptured()) {
            cameraController.UpdateFlyNavigation(in, timing);
        } else {
            if (in.IsMouseButtonPressedThisFrame(1) && inViewport) {
                rmbDragDistSq = 0.0F;
            }
            if (in.IsMouseButtonDown(1) && inViewport && timing.frameIndex > 0) {
                const float mdx = in.GetMouseDeltaX();
                const float mdy = in.GetMouseDeltaY();
                rmbDragDistSq += mdx * mdx + mdy * mdy;
            }
            cameraController.UpdateEditorNavigation(in, timing, inViewport, UiConsumesGamePointer());
            if (in.IsMouseButtonReleasedThisFrame(0)) {
                cameraController.EndOrbitDrag();
            }
        }

        if (!in.IsCursorCaptured() && !UiConsumesGamePointer()) {
            const Afire::Matrix4 view = cameraController.camera.ViewMatrix();
            const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
            const Afire::Matrix4 proj =
                    Afire::Matrix4::PerspectiveVulkan(Afire::DegreesToRadians(60.0F), aspect, 0.12F, 400.0F);
            const Afire::Matrix4 vp = proj * view;
            Afire::Matrix4 invVp{};
            Afire::Vector3 ro{};
            Afire::Vector3 rd{};
            Afire::Vector3 groundHit{};
            bool haveRay = false;
            if (vp.TryInvert(invVp) && TerrainScreenToWorldRay(fbW, fbH, mx, my, invVp, ro, rd)) {
                haveRay = true;
                const float rdLen = rd.Length();
                if (rdLen > 1.0e-6F) {
                    rd = Afire::Vector3{rd.x / rdLen, rd.y / rdLen, rd.z / rdLen};
                }
            }

            if (in.IsMouseButtonReleasedThisFrame(0)) {
                dragPlaced = nullptr;
                transformGizmo.EndDrag();
            }

            const bool haveGround = haveRay && RayIntersectPlaneY(ro, rd, 0.0F, groundHit);
            if (haveGround) {
                lastGroundHit = groundHit;
            }
            const bool altHeld = in.IsKeyDown(GLFW_KEY_LEFT_ALT) || in.IsKeyDown(GLFW_KEY_RIGHT_ALT);

            if (in.IsMouseButtonReleasedThisFrame(1) && inViewport && rmbDragDistSq < 64.0F && haveGround &&
                !playSession.IsActive()) {
                OpenSceneContextMenu(mx, my, groundHit, selectedObject, world);
            }

            if (cameraController.IsOrbitDragging() && in.IsMouseButtonDown(0) && timing.frameIndex > 0) {
                cameraController.UpdateOrbitDrag(in);
            } else if (haveRay && in.IsMouseButtonPressedThisFrame(0) && !playSession.IsActive()) {
                bool handledPress = false;
                if (altHeld && inViewport) {
                    Afire::Vector3 pivot = cameraController.orbitPivot;
                    if (selectedObject != nullptr) {
                        Afire::TransformComponent* selTr = selectedObject->GetComponent<Afire::TransformComponent>();
                        if (selTr != nullptr) {
                            pivot = selTr->GetLocalTransform().translation;
                        }
                    }
                    cameraController.BeginOrbitDrag(pivot);
                    handledPress = true;
                }
                if (!handledPress && selectedObject != nullptr) {
                    Afire::TransformComponent* selTr = selectedObject->GetComponent<Afire::TransformComponent>();
                    if (selTr != nullptr) {
                        const float ext = SelectionGizmoExtent(selectedObject);
                        if (transformGizmo.TryBeginDrag(ro, rd, *selTr, ext, *selectedObject)) {
                            dragPlaced = selectedObject;
                            handledPress = true;
                            SetStatusMessage(Afire::Utf8String(transformGizmo.GetInteractionHint()));
                        }
                    }
                }
                if (!handledPress) {
                    Afire::Vector3 pickHit{};
                    Afire::Scene* pickScene = context.TryGetScene();
                    if (pickScene != nullptr
                            && TryPickEditorRay(*pickScene, ro, rd, true, true, pickHit)) {
                        selectedObject = dragPlaced;
                        if (IsUserLight(selectedObject)) {
                            lightEditTarget = selectedObject;
                        } else {
                            lightEditTarget = nullptr;
                        }
                        SetStatusMessage(Afire::Utf8String("Selected — drag gizmo or hold LMB on ground to slide XZ."));
                    } else if (haveGround) {
                        selectedObject = nullptr;
                        lightEditTarget = nullptr;
                        dragPlaced = nullptr;
                        SetStatusMessage(Afire::Utf8String("Selection cleared."));
                    }
                }
            }

            if (!cameraController.IsOrbitDragging() && haveRay && in.IsMouseButtonDown(0) && dragPlaced != nullptr &&
                transformGizmo.IsDragging()) {
                Afire::TransformComponent* dtr = dragPlaced->GetComponent<Afire::TransformComponent>();
                if (dtr != nullptr) {
                    (void)transformGizmo.UpdateDrag(ro, rd, *dtr);
                }
            } else if (!cameraController.IsOrbitDragging() && haveRay && in.IsMouseButtonDown(0) &&
                       dragPlaced != nullptr && !transformGizmo.IsDragging() &&
                       transformGizmo.GetMode() == TransformGizmoMode::Translate) {
                Afire::Vector3 dragHit{};
                if (RayIntersectPlaneY(ro, rd, dragPlaneY, dragHit)) {
                    Afire::TransformComponent* dtr = dragPlaced->GetComponent<Afire::TransformComponent>();
                    if (dtr != nullptr) {
                        const Afire::Vector3 t = dtr->GetLocalTransform().translation;
                        dtr->SetTranslation({dragHit.x, t.y, dragHit.z});
                    }
                }
            }
        }

        if (selectedObject != nullptr) {
            selectionPulseTime += timing.deltaTimeSeconds;
        } else {
            selectionPulseTime = 0.0F;
        }

        ValidateLightEditTarget();

        std::string hud = std::format(
                "{} meshes · {} lights",
                static_cast<int>(contentModel.GetPlacedObjects().GetSize()),
                static_cast<int>(contentModel.GetUserLights().GetSize()));
        if (!statusMessage.IsEmpty()) {
            hud += " · ";
            hud += statusMessage.CStr();
        }
        helpHud.SetDetail(hud.c_str());
        helpHud.Update(timing, context);
        assetBrowser.SetEnabled(!playSession.IsActive());
    }

void SceneEditor3DDemo::Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context)
{
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
        const Afire::Matrix4 proj =
                Afire::Matrix4::PerspectiveVulkan(Afire::DegreesToRadians(60.0F), aspect, 0.12F, 400.0F);
        const Afire::Matrix4 view = cameraController.camera.ViewMatrix();
        const Afire::Matrix4 viewProj = proj * view;

        Afire::LitSceneSubmitOptions opts{};
        opts.WithDirectionalLight(
                        Afire::Vector3{0.35F, 0.82F, 0.38F}.Normalized(),
                        {1.0F, 0.97F, 0.92F},
                        0.92F)
                .WithAmbient({0.10F, 0.11F, 0.14F})
                .WithSceneForCulling(&scene);

        Afire::SceneRenderParams params{};
        world.Rendering().FillLit(
                context, viewProj, cameraController.camera.position, opts, params);

        if (selectedObject != nullptr) {
            const Afire::Matrix4 selectedWorld = selectedObject->GetWorldMatrix();
            const float pulse = 0.82F + 0.18F * std::sin(selectionPulseTime * 6.8F);
            const Afire::Vector3 rim{0.22F, 0.78F, 1.0F};
            auto highlightIfSelected = [&](Afire::SceneDrawItem& item) {
                if ((item.model.TranslationVector() - selectedWorld.TranslationVector()).LengthSquared() > 1.0e-4F) {
                    return;
                }
                item.emissiveColor = {
                        std::min(1.0F, item.emissiveColor.x + rim.x * 0.55F),
                        std::min(1.0F, item.emissiveColor.y + rim.y * 0.55F),
                        std::min(1.0F, item.emissiveColor.z + rim.z * 0.55F)};
                item.emissiveIntensity = item.emissiveIntensity + 2.5F * pulse;
                item.roughness = std::max(0.06F, item.roughness * 0.55F);
                item.albedo = {
                        std::min(1.0F, item.albedo.x * 1.06F + 0.03F),
                        std::min(1.0F, item.albedo.y * 1.04F + 0.05F),
                        std::min(1.0F, item.albedo.z * 1.12F + 0.06F)};
            };
            for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
                highlightIfSelected(params.draws[di]);
            }
            for (std::size_t di = 0; di < params.transparentDraws.GetSize(); ++di) {
                highlightIfSelected(params.transparentDraws[di]);
            }
        }

        if (selectedObject != nullptr) {
            Afire::TransformComponent* selTr = selectedObject->GetComponent<Afire::TransformComponent>();
            if (selTr != nullptr) {
                const float ext = SelectionGizmoExtent(selectedObject);
                Afire::Array<Afire::SceneDrawItem> gizmoDraws;
                gizmoDraws.Reserve(12);
                transformGizmo.AppendDraws(*selTr, ext, gizmoDraws);
                for (std::size_t gi = 0; gi < gizmoDraws.GetSize(); ++gi) {
                    params.draws.PushBack(gizmoDraws[gi]);
                }
            }
        }

        params.uiPaintOrderNext = 0U;
        Afire::PaintUiCanvases(world, params, fbW, fbH);

        scene.ForEachTextOverlay([&params](const Afire::TextOverlayComponent& tc) {
            Afire::ScreenTextDraw d{};
            d.text = tc.GetText();
            d.x = tc.GetScreenX();
            d.y = tc.GetScreenY();
            d.sizePixels = tc.GetFontSizePixels();
            d.color = tc.GetColor();
            d.alpha = tc.GetAlpha();
            d.paintOrder = params.NextUiPaintOrder();
            params.screenTexts.PushBack(Afire::MoveTemp(d));
        });

        helpHud.PatchSceneRenderParams(params, world);
        context.SetSceneRenderParams(params);
    }

void SceneEditor3DDemo::SetStatusMessage(const Afire::Utf8String& msg)
{
        statusMessage = msg;
    }

[[nodiscard]] float SceneEditor3DDemo::SelectionGizmoExtent(Afire::GameObject* go) const noexcept
{
        if (go == nullptr) {
            return 1.0F;
        }
        const Afire::TransformComponent* tr = go->GetComponent<Afire::TransformComponent>();
        if (tr == nullptr) {
            return 1.0F;
        }
        const Afire::Vector3 sc = tr->GetLocalTransform().scale;
        return std::max({sc.x, sc.y, sc.z, 1.0F});
}

void SceneEditor3DDemo::UnloadEditorSceneContent(Afire::GameWorld& w)
{
        if (sceneManager) {
            instanceTracker.UnloadAll(*sceneManager);
        }
        instanceTracker.Clear();
        loadedSceneId = Afire::kInvalidSceneInstanceId;
        sceneLoadInProgress = false;
        pendingLoadDocument = SceneDocument{};
        selectedObject = nullptr;
        dragPlaced = nullptr;
        transformGizmo.EndDrag();
        lightEditTarget = nullptr;
        contentModel.ClearManualObjects(w);
        contentModel.ClearLists();
    }

void SceneEditor3DDemo::ClearPlaced(Afire::GameWorld& w)
{
        UnloadEditorSceneContent(w);
    }

void SceneEditor3DDemo::RemoveEditorSelection(Afire::GameWorld& w, Afire::GameObject* go) noexcept
{
        if (go == nullptr) {
            return;
        }
        contentModel.RemoveTracked(go, w);
        if (selectedObject == go) {
            selectedObject = nullptr;
        }
        if (dragPlaced == go) {
            dragPlaced = nullptr;
        }
        if (lightEditTarget == go) {
            lightEditTarget = nullptr;
        }
        transformGizmo.EndDrag();
    }

void SceneEditor3DDemo::ClearUserLights(Afire::GameWorld& w)
{
        if (selectedObject != nullptr) {
            for (std::size_t i = 0; i < contentModel.GetUserLights().GetSize(); ++i) {
                if (contentModel.GetUserLights()[i] == selectedObject) {
                    selectedObject = nullptr;
                    break;
                }
            }
        }
        dragPlaced = nullptr;
        transformGizmo.EndDrag();
        lightEditTarget = nullptr;
        for (std::size_t i = 0; i < contentModel.GetUserLights().GetSize(); ++i) {
            if (contentModel.GetUserLights()[i] != nullptr) {
                w.DestroyGameObject(contentModel.GetUserLights()[i]);
            }
        }
        contentModel.GetUserLights().Clear();
    }

[[nodiscard]] bool SceneEditor3DDemo::IsUserLight(Afire::GameObject* go) const noexcept
{
        if (go == nullptr) {
            return false;
        }
        for (std::size_t i = 0; i < contentModel.GetUserLights().GetSize(); ++i) {
            if (contentModel.GetUserLights()[i] == go) {
                return true;
            }
        }
        return false;
    }

void SceneEditor3DDemo::ValidateLightEditTarget() noexcept
{
        if (lightEditTarget != nullptr && !IsUserLight(lightEditTarget)) {
            lightEditTarget = nullptr;
        }
    }

void SceneEditor3DDemo::SyncLightGizmoEmissive(Afire::GameObject* go) noexcept
{
        if (go == nullptr) {
            return;
        }
        Afire::PointLightComponent* pl = go->GetComponent<Afire::PointLightComponent>();
        Afire::MaterialComponent* mat = go->GetComponent<Afire::MaterialComponent>();
        if (pl == nullptr || mat == nullptr) {
            return;
        }
        const float glow = std::min(12.0F, pl->GetIntensity() * 1.35F);
        mat->SetEmissive(pl->GetColor(), glow);
    }

[[nodiscard]] Afire::GameObject* SceneEditor3DDemo::AddUserPointLightAt(
            Afire::GameWorld& w,
            const Afire::Vector3& pos,
            const Afire::Vector3& color,
            float intensity,
            float range)
{
        Afire::GameObject* go = w.Entities().Create();
        go->GetName() = Afire::Utf8String("SceneEditorUserLight");
        Afire::TransformComponent* tr = go->AddComponent<Afire::TransformComponent>();
        constexpr float kGizmoScale = 0.2F;
        tr->SetTranslation(pos);
        tr->SetUniformScale(kGizmoScale);
        go->AddComponent<Afire::PointLightComponent>(color, intensity, range)->SetCastsShadow(true);
        go->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{1.0F, 1.0F, 1.0F});
        if (Afire::MaterialComponent* m = go->AddComponent<Afire::MaterialComponent>()) {
            m->SetMetallic(0.12F);
            m->SetRoughness(0.35F);
            m->SetEmissive(color, 7.5F);
        }
        SyncLightGizmoEmissive(go);
        contentModel.TrackRoot(go);
        contentModel.TrackUserLight(go);
        return go;
    }

[[nodiscard]] bool SceneEditor3DDemo::TryPickEditorRay(
        Afire::Scene& scene,
        const Afire::Vector3& rayOrigin,
        const Afire::Vector3& rayDir,
        const bool pickMeshes,
        const bool pickLights,
        Afire::Vector3& outHit) noexcept
{
    dragPlaced = nullptr;
    float bestT = 1.0e30F;
    GameObject* bestGo = nullptr;
    Afire::Vector3 bestHit{};

    if (pickMeshes) {
        Afire::SceneRay ray{};
        ray.origin = rayOrigin;
        ray.direction = rayDir;
        ray.tMin = 1.0e-4F;
        ray.tMax = bestT;
        Afire::SceneRaycastHit hit{};
        Afire::SceneRaycastOptions opts{};
        opts.pickSkinnedMeshes = true;
        if (scene.RaycastPick(ray, hit, opts) && hit.object != nullptr) {
            GameObject* placedOwner = contentModel.FindPlacedOwner(hit.object);
            if (placedOwner != nullptr) {
                bestT = hit.distance;
                bestGo = placedOwner;
                bestHit = hit.pointWorld;
            }
        }
    }
    if (pickLights) {
        for (std::size_t j = contentModel.GetUserLights().GetSize(); j > 0U; --j) {
            Afire::GameObject* go = contentModel.GetUserLights()[j - 1U];
            if (go == nullptr) {
                continue;
            }
            Afire::TransformComponent* tr = go->GetComponent<Afire::TransformComponent>();
            if (tr == nullptr) {
                continue;
            }
            const Afire::Vector3 center = tr->GetLocalTransform().translation;
            const float scale = tr->GetLocalTransform().scale.x;
            const float radius = std::max(0.35F, 1.65F * scale);
            float t = 0.0F;
            if (TryRaycastSphereWorld(rayOrigin, rayDir, center, radius, 1.0e-4F, bestT, t)) {
                bestT = t;
                bestGo = go;
                bestHit = {rayOrigin.x + rayDir.x * t, rayOrigin.y + rayDir.y * t, rayOrigin.z + rayDir.z * t};
            }
        }
    }

    if (bestGo != nullptr) {
        dragPlaced = bestGo;
        dragPlaneY = bestHit.y;
        outHit = bestHit;
        return true;
    }
    return false;
}

void SceneEditor3DDemo::SaveSceneToFile(Afire::GameWorld& w)
{
        const Utf8String path = ScenePathResolver::BuildRuntimePath("scenes", "arena.afirescene");
        SceneCaptureContext ctx = contentModel.BuildCaptureContext();
        const auto includeEntity = [this](const GameObject* go) -> bool { return contentModel.ShouldCapture(go); };

        SceneSerializer serializer;
        SceneDocument document = serializer.Capture(w, ctx, includeEntity);
        document.header.name = Afire::Utf8String("Arena");
        document.header.assetsRoot = Afire::Utf8String(ScenePathResolver::AssetsRoot());
        if (!serializer.WriteToFile(document, path.CStr())) {
            SetStatusMessage(Afire::Utf8String("Save failed (could not open file)."));
            return;
        }
        const std::string saved = std::format(
                "Saved {} entities (afire_scene_v4) → scenes/arena.afirescene",
                document.entities.GetSize());
        SetStatusMessage(Afire::Utf8String(saved.c_str()));
    }

void SceneEditor3DDemo::FinalizeAsyncSceneLoad(Afire::GameWorld& w)
{
        if (loadedSceneId == Afire::kInvalidSceneInstanceId) {
            return;
        }
        SceneEditorContentBindingHooks hooks{};
        hooks.unitCubeAsset = &unitCubeAsset;
        hooks.syncLightGizmoEmissive = &SceneEditor3DDemo::SyncLightGizmoEmissive;
        contentModel.IntegrateLoadedInstance(w, loadedSceneId, pendingLoadDocument, hooks);
        instanceTracker.Register(loadedSceneId);
        selectedObject = nullptr;
        lightEditTarget = nullptr;
        const std::string loaded = std::format(
                "Loaded {} entities (SceneManager, async assets ready).",
                pendingLoadDocument.entities.GetSize());
        SetStatusMessage(Afire::Utf8String(loaded.c_str()));
        pendingLoadDocument = SceneDocument{};
    }

void SceneEditor3DDemo::LoadSceneFromFile(Afire::GameWorld& w)
{
        const Utf8String path = ScenePathResolver::BuildRuntimePath("scenes", "arena.afirescene");
        if (!ScenePathResolver::FileExists(path.CStr())) {
            SetStatusMessage(Afire::Utf8String("No save file yet (scenes/arena.afirescene)."));
            return;
        }
        std::FILE* peek = std::fopen(path.CStr(), "r");
        if (peek == nullptr) {
            SetStatusMessage(Afire::Utf8String("No save file yet (scenes/arena.afirescene)."));
            return;
        }
        char magic[64]{};
        if (std::fscanf(peek, "%63s", magic) != 1) {
            std::fclose(peek);
            SetStatusMessage(Afire::Utf8String("Invalid scene file header."));
            return;
        }
        std::fclose(peek);

        if (std::strcmp(magic, SceneDocument::kMagic) == 0 || std::strcmp(magic, SceneDocument::kMagicV3) == 0) {
            LoadSceneFromPath(w, "scenes/arena.afirescene");
            return;
        }

        const bool isV1 = std::strcmp(magic, "afire_scene_editor_v1") == 0;
        const bool isV2 = std::strcmp(magic, "afire_scene_editor_v2") == 0;
        if (!isV1 && !isV2) {
            SetStatusMessage(Afire::Utf8String("Invalid scene file header."));
            return;
        }
        std::FILE* f = std::fopen(path.CStr(), "r");
        if (f == nullptr) {
            SetStatusMessage(Afire::Utf8String("Could not reopen scene file."));
            return;
        }
        char magicAgain[64]{};
        if (std::fscanf(f, "%63s", magicAgain) != 1) {
            std::fclose(f);
            SetStatusMessage(Afire::Utf8String("Invalid scene file header."));
            return;
        }
        std::size_t n = 0;
        if (std::fscanf(f, "%zu", &n) != 1) {
            std::fclose(f);
            SetStatusMessage(Afire::Utf8String("Invalid scene file mesh count."));
            return;
        }
        {
            int c = 0;
            do {
                c = std::fgetc(f);
            } while (c != '\n' && c != EOF);
        }
        ClearPlaced(w);
        ClearUserLights(w);
        std::array<char, 512> lineBuf{};
        for (std::size_t k = 0; k < n; ++k) {
            if (std::fgets(lineBuf.data(), static_cast<int>(lineBuf.size()), f) == nullptr) {
                break;
            }
            char key[256]{};
            float sx = 1.0F;
            float sy = 1.0F;
            float sz = 1.0F;
            float tx = 0.0F;
            float ty = 0.0F;
            float tz = 0.0F;
            float qx = 0.0F;
            float qy = 0.0F;
            float qz = 0.0F;
            float qw = 1.0F;
            const int parsed = std::sscanf(
                    lineBuf.data(),
                    "%255s %f %f %f %f %f %f %f %f %f %f",
                    key,
                    &sx,
                    &sy,
                    &sz,
                    &tx,
                    &ty,
                    &tz,
                    &qx,
                    &qy,
                    &qz,
                    &qw);
            if (parsed < 11) {
                continue;
            }
            Afire::GameObject* go = w.Entities().Create();
            go->GetName() = Afire::Utf8String("SceneEditorPlaced");
            Afire::TransformComponent* tr = go->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation({tx, ty, tz});
            tr->SetRotation({qx, qy, qz, qw});
            tr->SetScale({sx, sy, sz});

            if (std::strcmp(key, "builtin:unit_cube") == 0) {
                go->AddComponent<Afire::MeshComponent>(
                        unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.72F, 0.58F, 0.42F});
                if (Afire::MaterialComponent* m = go->AddComponent<Afire::MaterialComponent>()) {
                    m->SetMetallic(0.04F);
                    m->SetRoughness(0.55F);
                }
            } else {
                Afire::Utf8String full(AFIRE_ASSETS_DIR);
                full.AppendUtf8("/");
                full.AppendUtf8(key);
                Afire::GltfAsset g{};
                if (!w.Assets().AwaitGltf(full.CStr(), g) || !g.mesh) {
                    w.DestroyGameObject(go);
                    continue;
                }
                Afire::GltfAssetBinder::BindRigidMesh(
                        *go, g, Afire::SceneMeshSlot::Custom, Afire::Vector3{1.0F, 1.0F, 1.0F}, full.CStr());
            }
            contentModel.TrackRoot(go);
            contentModel.TrackPlaced(go, Afire::Utf8String(key));
        }

        if (isV2) {
            std::size_t nl = 0;
            if (std::fscanf(f, "%zu", &nl) == 1) {
                int c2 = 0;
                do {
                    c2 = std::fgetc(f);
                } while (c2 != '\n' && c2 != EOF);
                for (std::size_t li = 0; li < nl; ++li) {
                    if (std::fgets(lineBuf.data(), static_cast<int>(lineBuf.size()), f) == nullptr) {
                        break;
                    }
                    float lx = 0.0F;
                    float ly = 0.0F;
                    float lz = 0.0F;
                    float cr = 1.0F;
                    float cg = 1.0F;
                    float cb = 1.0F;
                    float intens = 3.5F;
                    float rng = 20.0F;
                    if (std::sscanf(lineBuf.data(), "%f %f %f %f %f %f %f %f", &lx, &ly, &lz, &cr, &cg, &cb, &intens, &rng) == 8) {
                        (void)AddUserPointLightAt(w, {lx, ly, lz}, {cr, cg, cb}, intens, rng);
                    }
                }
            }
        }

        std::fclose(f);
        const std::string loaded = std::format(
                "Loaded {} meshes, {} lights from scene_editor/scene.txt",
                contentModel.GetPlacedObjects().GetSize(),
                contentModel.GetUserLights().GetSize());
        SetStatusMessage(Afire::Utf8String(loaded.c_str()));
    }

void SceneEditor3DDemo::ReloadSceneForPlayMode(Afire::GameWorld& w)
{
        UnloadEditorSceneContent(w);
        LoadSceneFromFile(w);
        if (sceneLoadInProgress && loadSession) {
            while (sceneLoadInProgress) {
                loadSession->Pump();
                if (loadedSceneId != Afire::kInvalidSceneInstanceId && loadSession->IsReady(loadedSceneId)) {
                    FinalizeAsyncSceneLoad(w);
                    sceneLoadInProgress = false;
                } else if (loadedSceneId != Afire::kInvalidSceneInstanceId && loadSession->HasFailed(loadedSceneId)) {
                    sceneLoadInProgress = false;
                    SetStatusMessage(Afire::Utf8String("Play mode failed (scene load error)."));
                    return;
                }
            }
        }
    }

void SceneEditor3DDemo::MaterialFilePath(char* out, const std::size_t outSz) noexcept
{
        if (out == nullptr || outSz == 0U) {
            return;
        }
        std::snprintf(out, outSz, "%s/materials/editor_selection.afiremat", AFIRE_BUILD_ASSETS_DIR);
}

void SceneEditor3DDemo::TrySaveSelectedMaterial(Afire::GameWorld& w)
{
        if (selectedObject == nullptr) {
            SetStatusMessage(Afire::Utf8String("Select an object with a MaterialComponent first."));
            return;
        }
        Afire::MaterialComponent* mat = selectedObject->GetComponent<Afire::MaterialComponent>();
        if (mat == nullptr) {
            SetStatusMessage(Afire::Utf8String("Selected object has no MaterialComponent."));
            return;
        }

        char path[512];
        MaterialFilePath(path, sizeof(path));
        constexpr const char* kAssetKey = "materials/editor_selection.afiremat";

        Afire::MaterialAsset asset{};
        asset.name = Afire::Utf8String(kAssetKey);
        asset.CaptureFromMaterial(*mat);
        if (!w.Assets().SaveMaterialAsset(path, asset, AFIRE_BUILD_ASSETS_DIR, &w.Assets().Cache())) {
            SetStatusMessage(Afire::Utf8String("Failed to save .afiremat file."));
            return;
        }
        w.Assets().RegisterMaterial(asset, kAssetKey);
        mat->SetMaterialAsset(w, kAssetKey);
        SetStatusMessage(Afire::Utf8String("Saved materials/editor_selection.afiremat (F10 to reload)."));
}

void SceneEditor3DDemo::TryLoadSelectedMaterial(Afire::GameWorld& w)
{
        if (selectedObject == nullptr) {
            SetStatusMessage(Afire::Utf8String("Select an object with a MaterialComponent first."));
            return;
        }
        Afire::MaterialComponent* mat = selectedObject->GetComponent<Afire::MaterialComponent>();
        if (mat == nullptr) {
            SetStatusMessage(Afire::Utf8String("Selected object has no MaterialComponent."));
            return;
        }

        constexpr const char* kAssetKey = "materials/editor_selection.afiremat";

        (void)w.Assets().ReleaseAsset(Afire::CachedAssetKind::Material, kAssetKey);
        w.Assets().InvalidateLoadState(kAssetKey, Afire::AssetLoadJobKind::Material);

        const Afire::AssetLoadOutcome<Afire::MaterialAsset> outcome = w.Assets().TryLoadMaterial(kAssetKey);
        if (!outcome.ok) {
            SetStatusMessage(Afire::Utf8String("Failed to load .afiremat (save with F9 first)."));
            return;
        }
        w.Assets().RegisterMaterial(outcome.value, kAssetKey);
        mat->SetMaterialAsset(w, kAssetKey);
        mat->TryApplyMaterialAsset(w);
        SetStatusMessage(Afire::Utf8String("Loaded materials/editor_selection.afiremat onto selection."));
}

void SceneEditor3DDemo::FocusCameraOnSelection() noexcept
{
        if (selectedObject == nullptr) {
            SetStatusMessage(Afire::Utf8String("Select an object in the viewport first."));
            return;
        }
        Afire::TransformComponent* tr = selectedObject->GetComponent<Afire::TransformComponent>();
        if (tr == nullptr) {
            return;
        }
        cameraController.FocusOn(tr->GetLocalTransform().translation);
        SetStatusMessage(Afire::Utf8String("Camera focused on selection."));
    }

void SceneEditor3DDemo::ResetEditorCamera() noexcept
{
        cameraController.ResetToDefault();
        SetStatusMessage(Afire::Utf8String("Camera reset to default view."));
    }


bool SceneEditor3DDemo::IsPointerInEditorViewport(const float cursorX, const int framebufferWidth) const noexcept
{
        return cursorX >= Afire::Ui::GetSceneEditorSidebarWidthPx() && cursorX < static_cast<float>(framebufferWidth);
    }

void SceneEditor3DDemo::SetupContextMenuCanvas(Afire::GameWorld& /*w*/)
{
        Afire::Ui::GetUiContextMenu().Close();
    }

void SceneEditor3DDemo::OpenSceneContextMenu(
        const float menuX,
        const float menuY,
        const Afire::Vector3& groundHit,
        Afire::GameObject* selection,
        Afire::GameWorld& world)
{
        ScenePlacementContext ctx = MakePlacementContext(world, groundHit, selection);
        Afire::Array<Afire::Utf8String> labels;
        placementActions.BuildMenu(labels, ctx);

        SceneEditor3DDemo* self = this;
        const Afire::Vector3 hit = groundHit;
        Afire::GameObject* selected = selection;
        Afire::Ui::GetUiContextMenu().Open(
                menuX,
                menuY,
                Afire::MoveTemp(labels),
                [self, hit, selected, &world](const int idx) {
                    ScenePlacementContext placementCtx = self->MakePlacementContext(world, hit, selected);
                    (void)self->placementActions.Execute(static_cast<std::size_t>(idx), placementCtx);
                });
    }

ScenePlacementContext SceneEditor3DDemo::MakePlacementContext(
        Afire::GameWorld& world,
        const Afire::Vector3& groundHit,
        Afire::GameObject* selection) noexcept
{
        ScenePlacementContext ctx{
                world,
                *sceneManager,
                contentModel,
                instanceTracker,
                prefabCatalog,
                groundHit,
                selection,
                unitCubeAsset,
                &SceneEditor3DDemo::SyncLightGizmoEmissive,
                &SceneEditor3DDemo::SetStatusFromPlacement,
                this,
        };
        return ctx;
}

void SceneEditor3DDemo::SetStatusFromPlacement(const char* message, void* userData) noexcept
{
        auto* self = static_cast<SceneEditor3DDemo*>(userData);
        if (self != nullptr && message != nullptr) {
            self->SetStatusMessage(Afire::Utf8String(message));
        }
}

bool SceneEditor3DDemo::PlacementImportGltf(ScenePlacementContext& ctx)
{
        auto* self = static_cast<SceneEditor3DDemo*>(ctx.statusUserData);
        if (self == nullptr) {
            return false;
        }
        const GltfImportService::ImportResult importResult =
                self->gltfImportService.ImportFromFilePickerAndPlace(ctx.world, ctx);
        self->SetStatusMessage(importResult.message);
        return importResult.ok;
    }

bool SceneEditor3DDemo::PlacementDeleteSelected(ScenePlacementContext& ctx)
{
        auto* self = static_cast<SceneEditor3DDemo*>(ctx.statusUserData);
        if (self == nullptr || ctx.selected == nullptr) {
            return false;
        }
        self->RemoveEditorSelection(ctx.world, ctx.selected);
        self->SetStatusMessage(Afire::Utf8String("Removed selection."));
        return true;
    }

bool SceneEditor3DDemo::PlacementDeleteAvailable(const ScenePlacementContext& ctx)
{
        return ctx.selected != nullptr;
    }

bool SceneEditor3DDemo::PlacementSaveScene(ScenePlacementContext& ctx)
{
        auto* self = static_cast<SceneEditor3DDemo*>(ctx.statusUserData);
        if (self == nullptr) {
            return false;
        }
        self->SaveSceneToFile(ctx.world);
        return true;
    }

bool SceneEditor3DDemo::PlacementLoadScene(ScenePlacementContext& ctx)
{
        auto* self = static_cast<SceneEditor3DDemo*>(ctx.statusUserData);
        if (self == nullptr) {
            return false;
        }
        self->LoadSceneFromFile(ctx.world);
        return true;
    }

void SceneEditor3DDemo::ReloadSceneForPlayModeStatic(Afire::GameWorld& world, void* userData) noexcept
{
        auto* self = static_cast<SceneEditor3DDemo*>(userData);
        if (self != nullptr) {
            self->ReloadSceneForPlayMode(world);
        }
    }

void SceneEditor3DDemo::LoadSceneFromPath(Afire::GameWorld& w, const char* relativeScenePath)
{
        if (relativeScenePath == nullptr || relativeScenePath[0] == '\0') {
            SetStatusMessage(Afire::Utf8String("Invalid scene path."));
            return;
        }
        const Utf8String path = ScenePathResolver::ResolveReadablePath(relativeScenePath);
        if (!ScenePathResolver::FileExists(path.CStr())) {
            SetStatusMessage(Afire::Utf8String("Scene file not found."));
            return;
        }
        std::FILE* peek = std::fopen(path.CStr(), "r");
        if (peek == nullptr) {
            SetStatusMessage(Afire::Utf8String("Could not open scene file."));
            return;
        }
        char magic[64]{};
        if (std::fscanf(peek, "%63s", magic) != 1) {
            std::fclose(peek);
            SetStatusMessage(Afire::Utf8String("Invalid scene file header."));
            return;
        }
        std::fclose(peek);

        if (std::strcmp(magic, SceneDocument::kMagic) == 0 || std::strcmp(magic, SceneDocument::kMagicV3) == 0) {
            SceneDocument document;
            SceneDeserializer deserializer;
            if (!deserializer.ReadFromFile(path.CStr(), document)) {
                SetStatusMessage(Afire::Utf8String("Invalid afire scene file."));
                return;
            }
            if (!sceneManager) {
                SetStatusMessage(Afire::Utf8String("Scene manager not initialized."));
                return;
            }
            ClearPlaced(w);
            ClearUserLights(w);
            pendingLoadDocument = document;
            SceneLoadOptions options{};
            options.assetsRoot = ScenePathResolver::AssetsRoot();
            options.additive = true;
            loadedSceneId = sceneManager->BeginLoadSceneAsync(document, path.CStr(), options);
            if (loadedSceneId == Afire::kInvalidSceneInstanceId) {
                pendingLoadDocument = SceneDocument{};
                SetStatusMessage(Afire::Utf8String("Scene load failed to start."));
                return;
            }
            sceneLoadInProgress = true;
            selectedObject = nullptr;
            lightEditTarget = nullptr;
            if (sceneManager->IsSceneReady(loadedSceneId)) {
                FinalizeAsyncSceneLoad(w);
                sceneLoadInProgress = false;
            } else {
                SetStatusMessage(Afire::Utf8String("Loading scene (async assets)…"));
            }
            return;
        }

        SetStatusMessage(Afire::Utf8String("Unsupported scene format (use afire_scene_v4)."));
    }

void SceneEditor3DDemo::PlacePrefabFromAsset(Afire::GameWorld& /*w*/, const SceneEditorAssetEntry& entry)
{
        if (entry.kind != SceneEditorAssetKind::Prefab || !sceneManager) {
            SetStatusMessage(Afire::Utf8String("Select a prefab in the asset browser."));
            return;
        }
        const Utf8String path = ScenePathResolver::ResolveReadablePath(entry.relativePath.CStr());
        PrefabInstantiateOptions options{};
        options.assetsRoot = ScenePathResolver::AssetsRoot();
        options.position = {lastGroundHit.x, 0.0F, lastGroundHit.z};
        options.additive = true;
        options.pumpUntilReady = true;

        const PrefabInstantiateResult result = sceneManager->InstantiatePrefab(path.CStr(), options);
        if (!result.ready || result.rootObjects.IsEmpty()) {
            SetStatusMessage(Afire::Utf8String("Could not instantiate prefab."));
            return;
        }

        instanceTracker.Register(result.instanceId);
        Utf8String captureHint = entry.relativePath;
        for (std::size_t i = 0; i < result.rootObjects.GetSize(); ++i) {
            GameObject* root = result.rootObjects[i];
            if (root == nullptr) {
                continue;
            }
            contentModel.TrackRoot(root);
            contentModel.TrackPlaced(root, captureHint);
            selectedObject = root;
        }
        SetStatusMessage(Afire::Utf8String("Placed prefab from asset browser."));
    }

void SceneEditor3DDemo::OnAssetBrowserPlacePrefab(const SceneEditorAssetEntry& entry)
{
        if (playSession.IsActive() || editorWorld == nullptr) {
            return;
        }
        PlacePrefabFromAsset(*editorWorld, entry);
    }

void SceneEditor3DDemo::OnAssetBrowserLoadScene(const SceneEditorAssetEntry& entry)
{
        if (playSession.IsActive() || editorWorld == nullptr) {
            return;
        }
        if (entry.kind != SceneEditorAssetKind::Scene) {
            SetStatusMessage(Afire::Utf8String("Select a scene in the asset browser."));
            return;
        }
        LoadSceneFromPath(*editorWorld, entry.relativePath.CStr());
    }

void SceneEditor3DDemo::OnAssetBrowserImportGltf()
{
        if (playSession.IsActive() || editorWorld == nullptr) {
            return;
        }
        ScenePlacementContext placementCtx = MakePlacementContext(*editorWorld, lastGroundHit, selectedObject);
        const GltfImportService::ImportResult importResult =
                gltfImportService.ImportFromFilePickerAndPlace(*editorWorld, placementCtx);
        SetStatusMessage(importResult.message);
        if (importResult.ok) {
            assetCatalog.Refresh();
            assetBrowser.RefreshListFromCatalog();
        }
    }

void SceneEditor3DDemo::OnAssetBrowserRefreshCatalog()
{
        assetCatalog.Refresh();
        assetBrowser.RefreshListFromCatalog();
        SetStatusMessage(Afire::Utf8String("Asset list refreshed."));
    }

}  // namespace Afire
