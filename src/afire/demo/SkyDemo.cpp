#include "afire/demo/SkyDemo.hpp"

#include "afire/config.hpp"
#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/render/lighting/SceneLightingResolver.hpp"
#include "afire/render/scene/SceneGroundExtent.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/scene/volume/RenderVolumes.hpp"

namespace Afire {
namespace {

bool TryLoadSkyHdrTexture(Afire::GameWorld& w, Afire::SharedPtr<Afire::Texture2D>& outTex, Afire::Utf8String& outLabel) {
    Afire::Texture2D decoded;
    if (Afire::Texture2D::TryLoadFromFile(AFIRE_SKY_TEXTURE_PATH, decoded)) {
        outTex = Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(decoded));
        w.Assets().RegisterTexture(outTex, "afire/demo/sky_equirect");
        outLabel = Afire::Utf8String("HDR (build default)");
        return true;
    }

    static constexpr const char* kRelativeHdrPaths[] = {
            "/textures/sky/venice_sunset_1k.hdr",
            "/textures/sky/studio_small_08_1k.hdr",
            "/textures/sky/equirect_sky_1k.hdr",
    };
    static constexpr const char* kLabels[] = {
            "venice_sunset_1k",
            "studio_small_08_1k",
            "equirect_sky_1k",
    };
    static constexpr const char* kRoots[] = {AFIRE_ASSETS_DIR, AFIRE_BUILD_ASSETS_DIR, "assets", nullptr};

    for (std::size_t pi = 0; pi < sizeof(kRelativeHdrPaths) / sizeof(kRelativeHdrPaths[0]); ++pi) {
        for (std::size_t ri = 0; kRoots[ri] != nullptr; ++ri) {
            Afire::Utf8String path(kRoots[ri]);
            path.AppendUtf8(kRelativeHdrPaths[pi]);
            if (Afire::Texture2D::TryLoadFromFile(path.CStr(), decoded)) {
                outTex = Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(decoded));
                w.Assets().RegisterTexture(outTex, "afire/demo/sky_equirect");
                outLabel = Afire::Utf8String(kLabels[pi]);
                return true;
            }
        }
    }
    return false;
}

Afire::GameObject* SpawnReferenceCube(
        Afire::GameWorld& w,
        const Afire::SharedPtr<Afire::Mesh>& mesh,
        const Afire::Vector3& pos,
        const float uniformScale,
        const Afire::Vector3& albedo,
        const float roughness,
        const float metallic) {
    Afire::GameObject* cube = w.Entities().Create();
    cube->GetName() = Afire::Utf8String("SkyDemoProp");
    Afire::TransformComponent* tr = cube->AddComponent<Afire::TransformComponent>();
    tr->SetTranslation(pos);
    tr->SetUniformScale(uniformScale);
    cube->AddComponent<Afire::MeshComponent>(mesh, Afire::SceneMeshSlot::UnitCube, albedo);
    if (Afire::MaterialComponent* mat = cube->AddComponent<Afire::MaterialComponent>()) {
        mat->SetRoughness(roughness);
        mat->SetMetallic(metallic);
    }
    return cube;
}

}  // namespace

void SkyDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context)
{
        roots.Clear();
        skyModeIndex = 0;
        sceneTime = 0.0F;
        ssaoEnabled = true;
        skySourceLabel = Afire::Utf8String{};

        skyBoxMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("SkyEnvSphere"));
        *skyBoxMesh = Afire::Mesh::CreateSkySphere(1.0F, 32, 64);
        skyPlaneMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("SkyPlaneMesh"));
        *skyPlaneMesh = Afire::Mesh::CreateSkyBillboardPlane(1.0F, 1.0F);

        skyEquirectTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("SkyEquirect"));
        skyHasEquirect = TryLoadSkyHdrTexture(w, skyEquirectTex, skySourceLabel);

        groundDiffTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("SkyDemoGroundDiffuse"));
        bool groundFromTiles = false;
        if (DemoAssets::TryLoadTerrainDemoSoilTexture(*groundDiffTex)) {
            w.Assets().RegisterTexture(groundDiffTex, "afire/demo/ground_soil");
        } else {
            const DemoAssets::RandomSoilGroundResult baked =
                    DemoAssets::BuildJitteredSoilWithGrassPatchesTexture(768U, 0x5F3759DFU);
            *groundDiffTex = Afire::MoveTemp(baked.texture);
            groundFromTiles = baked.fromKenneyTiles;
            w.Assets().RegisterTexture(groundDiffTex, "afire/demo/ground_baked");
        }

        const float groundWorldSpan = DemoAssets::ProceduralTextureSpanWorldUnits(Afire::kSceneGroundHalfExtent);
        groundAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("SkyDemoGround"));
        *groundAsset = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent, groundWorldSpan);
        w.Assets().RegisterMesh(groundAsset, "afire/demo/ground");

        groundObject = w.Entities().Create();
        groundObject->GetName() = Afire::Utf8String("Ground");
        groundObject->AddComponent<Afire::TransformComponent>();
        groundObject->AddComponent<Afire::MeshComponent>(
                groundAsset, Afire::SceneMeshSlot::GroundPlane, Afire::Vector3::One);
        if (Afire::MaterialComponent* gm = groundObject->AddComponent<Afire::MaterialComponent>(
                    groundDiffTex, Afire::Vector3{1.0F, 0.98F, 0.94F})) {
            gm->SetRoughness(groundFromTiles ? 0.93F : 0.91F);
            gm->SetMetallic(0.0F);
        }
        roots.PushBack(groundObject);

        unitCubeAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("SkyDemoCube"));
        *unitCubeAsset = Afire::Mesh::CreateUnitCube();
        w.Assets().RegisterMesh(unitCubeAsset, "afire/demo/unit_cube");

        roots.PushBack(SpawnReferenceCube(
                w, unitCubeAsset, {0.0F, 0.62F, 0.0F}, 1.25F, {0.78F, 0.52F, 0.28F}, 0.42F, 0.08F));
        roots.PushBack(SpawnReferenceCube(
                w, unitCubeAsset, {-5.5F, 0.48F, 3.2F}, 0.95F, {0.62F, 0.66F, 0.72F}, 0.55F, 0.18F));
        roots.PushBack(SpawnReferenceCube(
                w, unitCubeAsset, {4.8F, 0.56F, -3.6F}, 1.05F, {0.84F, 0.44F, 0.30F}, 0.38F, 0.12F));

        skyObject = w.Entities().Create();
        skyObject->GetName() = Afire::Utf8String("SkyEnvironment");
        skyTransform = skyObject->AddComponent<Afire::TransformComponent>();
        skyMesh = skyObject->AddComponent<Afire::MeshComponent>(skyBoxMesh, Afire::Vector3::One);
        sky = skyObject->AddComponent<Afire::SkyComponent>(Afire::SceneSkyMode::Box);
        skyMat = skyObject->AddComponent<Afire::MaterialComponent>();
        roots.PushBack(skyObject);
        ApplySkyModeVisuals();

        Afire::GameObject* postGo = w.Entities().Create();
        postGo->GetName() = Afire::Utf8String("SkyPostVolume");
        postGo->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 2.0F, 0.0F});
        postVolume = postGo->AddComponent<Afire::PostProcessVolumeComponent>();
        postVolume->SetHalfExtents({18.0F, 6.0F, 18.0F});
        postVolume->SetSsaoEnabled(ssaoEnabled);
        postVolume->SetExposure(1.06F);
        roots.PushBack(postGo);

        helpHud.Mount(w, "Sky");
        helpHud.SetControlHints("M cycle box / dome / plane | O SSAO | F1 mouse capture | WASD fly");
        const char* src = skyHasEquirect ? skySourceLabel.CStr() : "procedural fallback";
        helpHud.SetDetail(src);

        context.GetInput().SetCursorCaptured(true);
        camera.position = {0.0F, 4.5F, 14.0F};
        camera.SnapLookAt({0.0F, 1.2F, 0.0F});
    }

void SkyDemo::Unload(Afire::GameWorld& w)
{
        helpHud.Unmount(w);
        for (std::size_t i = 0; i < roots.GetSize(); ++i) {
            if (roots[i] != nullptr) {
                w.DestroyGameObject(roots[i]);
            }
        }
        roots.Clear();
        groundObject = nullptr;
        skyObject = nullptr;
        skyTransform = nullptr;
        skyMesh = nullptr;
        sky = nullptr;
        skyMat = nullptr;
        postVolume = nullptr;
        groundDiffTex.Reset();
        skyEquirectTex.Reset();
        skyHasEquirect = false;
        skySourceLabel = Afire::Utf8String{};
    }

void SkyDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context)
{
        sceneTime += timing.deltaTimeSeconds;
        Afire::IInput& in = context.GetInput();
        if (in.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
            in.SetCursorCaptured(!in.IsCursorCaptured());
        }
        if (in.IsCursorCaptured()) {
            if (timing.frameIndex > 0) {
                camera.AddLook(in.GetMouseDeltaX(), in.GetMouseDeltaY());
            }
            camera.ProcessMovement(in, timing.deltaTimeSeconds);
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_M)) {
            skyModeIndex = (skyModeIndex + 1) % 3;
            ApplySkyModeVisuals();
            const char* label = "SkyBox";
            if (skyModeIndex == 1) {
                label = "SkyDome";
            } else if (skyModeIndex == 2) {
                label = "SkyPlane";
            }
            const char* src = skyHasEquirect ? skySourceLabel.CStr() : "procedural fallback";
            char detail[128]{};
            std::snprintf(detail, sizeof(detail), "%s — %s — SSAO %s", label, src, ssaoEnabled ? "on" : "off");
            helpHud.SetDetail(detail);
        }
        if (in.IsKeyPressedThisFrame(GLFW_KEY_O)) {
            ssaoEnabled = !ssaoEnabled;
            if (postVolume != nullptr) {
                postVolume->SetSsaoEnabled(ssaoEnabled);
            }
            const char* label = "SkyBox";
            if (skyModeIndex == 1) {
                label = "SkyDome";
            } else if (skyModeIndex == 2) {
                label = "SkyPlane";
            }
            const char* src = skyHasEquirect ? skySourceLabel.CStr() : "procedural fallback";
            char detail[128]{};
            std::snprintf(detail, sizeof(detail), "%s — %s — SSAO %s", label, src, ssaoEnabled ? "on" : "off");
            helpHud.SetDetail(detail);
        }

        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        skyLastFbW = fbW;
        skyLastFbH = fbH;
        UpdateSkyTransform(fbW, fbH);

        helpHud.Update(timing, context);
    }

void SkyDemo::Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context)
{
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        UpdateSkyTransform(fbW, fbH);
        const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;

        const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(
                Afire::DegreesToRadians(kSkyDemoFovYDeg), aspect, 0.12F, 400.0F);
        const Afire::Matrix4 view = camera.ViewMatrix();
        const Afire::Matrix4 viewProj = proj * view;

        Afire::LitSceneSubmitOptions opts{};
        opts.WithDirectionalLight(
                        Afire::Vector3{0.42F, 0.82F, 0.28F}.Normalized(),
                        {1.0F, 0.97F, 0.90F},
                        1.0F)
                .WithAmbient({0.13F, 0.14F, 0.17F})
                .WithSceneForCulling(&scene);
        Afire::SceneRenderParams params{};
        world.Rendering().FillLit(context, viewProj, camera.position, opts, params);
        params.directionalShadowsEnabled = true;
        params.shadowDepthSampleFlipV = true;
        params.punctualShadowsEnabled = false;
        params.iblEnabled = false;
        params.iblUseHdrSkyEnvironment = false;
        params.ssaoEnabled = ssaoEnabled;
        Afire::PaintUiCanvases(world, params, fbW, fbH);
        helpHud.PatchSceneRenderParams(params, world);
        context.SetSceneRenderParams(params);
    }

void SkyDemo::ApplySkyModeVisuals()
{
        if (sky == nullptr || skyMesh == nullptr || skyMat == nullptr) {
            return;
        }
        if (skyModeIndex == 0) {
            skyMesh->SetMesh(skyBoxMesh);
            sky->SetSkyMode(Afire::SceneSkyMode::Box);
            if (skyHasEquirect) {
                sky->SetTint(Afire::Vector3::One);
                skyMesh->SetAlbedo(Afire::Vector3::One);
                skyMat->SetBaseColorTexture(skyEquirectTex);
            } else {
                sky->SetTint({0.22F, 0.34F, 0.58F});
                skyMesh->SetAlbedo(sky->GetTint());
                skyMat->SetBaseColorTexture(Afire::SharedPtr<Afire::Texture2D>{});
            }
        } else if (skyModeIndex == 1) {
            skyMesh->SetMesh(skyBoxMesh);
            sky->SetSkyMode(Afire::SceneSkyMode::Dome);
            if (skyHasEquirect) {
                sky->SetTint(Afire::Vector3::One);
                skyMesh->SetAlbedo(Afire::Vector3::One);
                skyMat->SetBaseColorTexture(skyEquirectTex);
            } else {
                sky->SetTint({0.28F, 0.2F, 0.42F});
                skyMesh->SetAlbedo(sky->GetTint());
                skyMat->SetBaseColorTexture(Afire::SharedPtr<Afire::Texture2D>{});
            }
        } else {
            skyMesh->SetMesh(skyHasEquirect ? skyBoxMesh : skyPlaneMesh);
            sky->SetSkyMode(Afire::SceneSkyMode::Plane);
            if (skyHasEquirect) {
                sky->SetTint(Afire::Vector3::One);
                skyMesh->SetAlbedo(Afire::Vector3::One);
                skyMat->SetBaseColorTexture(skyEquirectTex);
            } else {
                sky->SetTint(Afire::Vector3::One);
                skyMesh->SetAlbedo(Afire::Vector3::One);
                skyMat->SetBaseColorTexture(Afire::SharedPtr<Afire::Texture2D>{});
            }
        }
        UpdateSkyTransform(skyLastFbW, skyLastFbH);
    }

void SkyDemo::UpdateSkyTransform(int fbW, int fbH)
{
        if (skyTransform == nullptr) {
            return;
        }
        if (skyModeIndex < 2 || (skyModeIndex == 2 && skyHasEquirect)) {
            skyTransform->SetTranslation(camera.position);
            skyTransform->SetRotation(Afire::Quaternion::Identity);
            const float sc = (skyModeIndex == 1) ? 96.0F : 102.0F;
            skyTransform->SetUniformScale(sc);
        } else {
            const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
            constexpr float kBackDist = 40.0F;
            constexpr float kFovMargin = 1.72F;
            const Afire::Vector3 f = camera.Forward().Normalized();
            const Afire::Vector3 center = camera.position - f * kBackDist;
            Afire::Vector3 r = Afire::Vector3::Cross(f, Afire::Vector3::UnitY);
            if (r.LengthSquared() < 1.0e-10F) {
                r = Afire::Vector3::Cross(f, Afire::Vector3::UnitX);
                if (r.LengthSquared() < 1.0e-10F) {
                    r = Afire::Vector3::UnitX;
                }
            }
            r = r.Normalized();
            const Afire::Vector3 u = Afire::Vector3::Cross(r, f).Normalized();
            const Afire::Quaternion q = QuaternionFromRotationColumns(r, u, f).Normalized();
            skyTransform->SetTranslation(center);
            skyTransform->SetRotation(q);
            const float tanHalf = std::tan(Afire::DegreesToRadians(kSkyDemoFovYDeg) * 0.5F);
            const float halfH = tanHalf * kBackDist * kFovMargin;
            const float halfW = halfH * aspect;
            skyTransform->SetScale({halfW, halfH, 1.0F});
        }
    }
}  // namespace Afire
