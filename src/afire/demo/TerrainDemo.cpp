#include "afire/demo/TerrainDemo.hpp"
#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"

namespace Afire {

void TerrainDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context)
{
        roots.Clear();
        terrainObject = nullptr;
        terrainComp = nullptr;
        editCursorObject = nullptr;
        editCursorTransform = nullptr;
        editCursorMaterial = nullptr;
        markerObject = nullptr;

        groundTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("TerrainGround"));
        if (!DemoAssets::TryLoadTerrainDemoSoilTexture(*groundTex)) {
            *groundTex = Afire::Texture2D::CreateVariedSoilGroundPattern(1024, 1024);
        }
        w.Assets().RegisterTexture(groundTex, "afire/terrain/ground");

        Afire::TerrainGeneratorSettings ts{};
        ts.subdivX = 288;
        ts.subdivZ = 288;
        ts.halfExtentX = 220.0F;
        ts.halfExtentZ = 220.0F;
        ts.worldUnitsPerTextureRepeat = DemoAssets::ProceduralTextureSpanWorldUnits(ts.halfExtentX);
        ts.heightScale = 26.0F;
        ts.noiseScale = 0.0135F;
        ts.octaves = 6;
        ts.persistence = 0.5F;
        ts.lacunarity = 2.05F;
        ts.seed = 0xC047ACEEu;

        terrainObject = w.Entities().Create();
        terrainObject->GetName() = Afire::Utf8String("ProceduralTerrain");
        terrainObject->AddComponent<Afire::TransformComponent>();
        terrainObject->AddComponent<Afire::TerrainComponent>(ts);
        terrainComp = terrainObject->GetComponent<Afire::TerrainComponent>();
        if (Afire::MaterialComponent* m = terrainObject->AddComponent<Afire::MaterialComponent>(
                    groundTex, Afire::Vector3::One)) {
            m->SetMetallic(0.02F);
            m->SetRoughness(0.94F);
        }
        roots.PushBack(terrainObject);

        unitCubeAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("TerrainMarkerCube"));
        *unitCubeAsset = Afire::Mesh::CreateUnitCube();
        w.Assets().RegisterMesh(unitCubeAsset, "afire/terrain/marker_cube");
        markerObject = w.Entities().Create();
        markerObject->GetName() = Afire::Utf8String("TerrainMarker");
        {
            Afire::TransformComponent* tr = markerObject->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation({55.0F, 9.0F, 72.0F});
            tr->SetUniformScale(0.9F);
        }
        markerObject->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.85F, 0.38F, 0.22F});
        if (Afire::MaterialComponent* em = markerObject->AddComponent<Afire::MaterialComponent>()) {
            em->SetEmissive({0.95F, 0.42F, 0.12F}, 2.1F);
            em->SetRoughness(0.38F);
        }
        roots.PushBack(markerObject);

        editCursorObject = w.Entities().Create();
        editCursorObject->GetName() = Afire::Utf8String("TerrainEditCursor");
        editCursorTransform = editCursorObject->AddComponent<Afire::TransformComponent>();
        editCursorTransform->SetUniformScale(0.34F);
        editCursorTransform->SetTranslation({0.0F, -2000.0F, 0.0F});
        editCursorObject->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.2F, 0.95F, 1.0F});
        if (Afire::MaterialComponent* m = editCursorObject->AddComponent<Afire::MaterialComponent>()) {
            m->SetEmissive({0.18F, 0.92F, 1.0F}, 4.2F);
            m->SetRoughness(0.25F);
            editCursorMaterial = m;
        }
        roots.PushBack(editCursorObject);

        AddPointLight(w, {92.0F, 52.0F, 78.0F}, {0.4F, 0.75F, 1.0F}, 7.0F, 260.0F);
        AddPointLight(w, {-105.0F, 34.0F, -72.0F}, {1.0F, 0.55F, 0.28F}, 5.8F, 240.0F);

        helpHud.Mount(w, "Terrain");
        helpHud.SetControlHints("cyan dot = aim · LMB/RMB sculpt · R reset · F1 mouse");

        context.GetInput().SetCursorCaptured(true);
        camera.position = {0.0F, 62.0F, 228.0F};
        camera.SnapLookAt({0.0F, 14.0F, 0.0F});
    }

void TerrainDemo::Unload(Afire::GameWorld& w)
{
        helpHud.Unmount(w);
        for (std::size_t i = 0; i < roots.GetSize(); ++i) {
            if (roots[i] != nullptr) {
                w.DestroyGameObject(roots[i]);
            }
        }
        roots.Clear();
        terrainObject = nullptr;
        terrainComp = nullptr;
        editCursorObject = nullptr;
        editCursorTransform = nullptr;
        editCursorMaterial = nullptr;
        markerObject = nullptr;
        unitCubeAsset.Reset();
        groundTex.Reset();
    }

void TerrainDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context)
{
        Afire::IInput& in = context.GetInput();
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        if (in.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
            in.SetCursorCaptured(!in.IsCursorCaptured());
        }
        if (in.IsCursorCaptured()) {
            if (timing.frameIndex > 0) {
                camera.AddLook(in.GetMouseDeltaX(), in.GetMouseDeltaY());
            }
            camera.ProcessMovement(in, timing.deltaTimeSeconds);
        }
        if (terrainComp != nullptr && terrainObject != nullptr) {
            if (in.IsKeyPressedThisFrame(GLFW_KEY_R)) {
                terrainComp->ResetHeightsToProcedural(*terrainObject);
            }

            Afire::Vector3 ro{};
            Afire::Vector3 rd{};
            bool haveRay = false;
            if (in.IsCursorCaptured()) {
                ro = camera.position;
                rd = camera.Forward();
                haveRay = rd.LengthSquared() > 1.0e-12F;
            } else {
                float mx = 0.0F;
                float my = 0.0F;
                in.GetCursorFramebufferPixels(mx, my, fbW, fbH);
                const Afire::Matrix4 view = camera.ViewMatrix();
                const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
                const Afire::Matrix4 proj =
                        Afire::Matrix4::PerspectiveVulkan(Afire::DegreesToRadians(60.0F), aspect, 0.12F, 900.0F);
                const Afire::Matrix4 vp = proj * view;
                Afire::Matrix4 invVp{};
                if (vp.TryInvert(invVp)) {
                    haveRay = TerrainScreenToWorldRay(fbW, fbH, mx, my, invVp, ro, rd);
                }
            }

            Afire::Vector3 hit{};
            const bool aimHit = haveRay && terrainComp->TryRaycastWorld(*terrainObject, ro, rd, 750.0F, hit);

            if (editCursorTransform != nullptr) {
                if (aimHit) {
                    editCursorTransform->SetTranslation(Afire::Vector3{hit.x, hit.y + 0.18F, hit.z});
                    if (editCursorMaterial != nullptr) {
                        const bool leftDown = in.IsMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT);
                        const bool rightDown = in.IsMouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT);
                        if (leftDown) {
                            editCursorMaterial->SetEmissive({0.35F, 1.0F, 0.48F}, 5.8F);
                        } else if (rightDown) {
                            editCursorMaterial->SetEmissive({1.0F, 0.36F, 0.2F}, 5.8F);
                        } else {
                            editCursorMaterial->SetEmissive({0.18F, 0.92F, 1.0F}, 4.2F);
                        }
                    }
                } else {
                    editCursorTransform->SetTranslation({0.0F, -2000.0F, 0.0F});
                }
            }

            const bool left = in.IsMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT);
            const bool right = in.IsMouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT);
            if ((left || right) && aimHit) {
                const float strength = 48.0F * timing.deltaTimeSeconds;
                const float delta = left ? strength : -strength;
                terrainComp->ApplyHeightBrushWorld(*terrainObject, hit, 10.0F, delta);
            }
        }
        helpHud.Update(timing, context);
    }

void TerrainDemo::Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context)
{
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;

        const Afire::Matrix4 proj =
                Afire::Matrix4::PerspectiveVulkan(Afire::DegreesToRadians(60.0F), aspect, 0.12F, 900.0F);
        const Afire::Matrix4 view = camera.ViewMatrix();
        const Afire::Matrix4 viewProj = proj * view;

        Afire::LitSceneSubmitOptions opts{};
        opts.WithDirectionalLight(
                        Afire::Vector3{0.38F, 0.82F, 0.35F}.Normalized(),
                        {1.0F, 0.97F, 0.9F},
                        0.95F)
                .WithAmbient({0.10F, 0.12F, 0.14F})
                .WithSceneTime(0.48F)
                .WithSceneForCulling(&scene);

        Afire::SceneRenderParams params{};
        world.Rendering().FillLit(context, viewProj, camera.position, opts, params);
        params.lightingProfile = Afire::SceneLightingProfile::Outdoor;
        params.useTimeOfDay = true;
        params.timeOfDay = 0.48F;
        params.shadowCascadeFar = 900.0F;
        params.worldClearColorEnabled = true;
        params.worldClearColor = {0.42F, 0.62F, 0.92F};
        Afire::PaintUiCanvases(world, params, fbW, fbH);
        helpHud.PatchSceneRenderParams(params, world);
        context.SetSceneRenderParams(params);
    }

void TerrainDemo::AddPointLight(
            Afire::GameWorld& w,
            Afire::Vector3 position,
            Afire::Vector3 color,
            float intensity,
            float range)
{
        Afire::GameObject* light = w.Entities().Create();
        light->GetName() = Afire::Utf8String("TerrainPointLight");
        Afire::TransformComponent* tr = light->AddComponent<Afire::TransformComponent>();
        tr->SetTranslation(position);
        light->AddComponent<Afire::PointLightComponent>(color, intensity, range)->SetCastsShadow(true);
        roots.PushBack(light);
    }
}  // namespace Afire
