#include "afire/demo/TimeOfDayDemo.hpp"

#include "afire/config.hpp"
#include "afire/ecs/components/world/TimeOfDayDriverComponent.hpp"
#include "afire/ecs/components/rendering/FogVolumeComponent.hpp"
#include "afire/ecs/components/rendering/PostProcessVolumeComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>

namespace Afire {

namespace {

[[nodiscard]] const char* TimeOfDayPhaseLabel(const float t) noexcept {
    if (t < 0.08F || t > 0.92F) {
        return "Night";
    }
    if (t < 0.22F) {
        return "Dawn / sunrise";
    }
    if (t < 0.42F) {
        return "Morning";
    }
    if (t < 0.58F) {
        return "Midday (sunshine)";
    }
    if (t < 0.72F) {
        return "Afternoon";
    }
    if (t < 0.88F) {
        return "Sunset";
    }
    return "Dusk";
}

[[nodiscard]] float Wrap01(float x) noexcept {
    x = std::fmod(x, 1.0F);
    if (x < 0.0F) {
        x += 1.0F;
    }
    return x;
}

[[nodiscard]] bool TryResolveModelPath(const char* relativePath, char* outPath, const std::size_t outSize) {
    if (relativePath == nullptr || relativePath[0] == '\0' || outPath == nullptr || outSize == 0) {
        return false;
    }
    const char* roots[] = {AFIRE_ASSETS_DIR, AFIRE_BUILD_ASSETS_DIR, "assets", nullptr};
    for (std::size_t ri = 0; roots[ri] != nullptr; ++ri) {
        std::snprintf(outPath, outSize, "%s%s", roots[ri], relativePath);
        FILE* f = std::fopen(outPath, "rb");
        if (f != nullptr) {
            std::fclose(f);
            return true;
        }
    }
    return false;
}

}  // namespace

namespace {

void VisitObjectTree(Afire::GameObject* object, const std::function<void(Afire::GameObject&)>& visitor) {
    if (object == nullptr) {
        return;
    }
    visitor(*object);
    const Afire::Array<Afire::GameObject*>& children = object->GetChildren();
    for (std::size_t i = 0; i < children.GetSize(); ++i) {
        VisitObjectTree(children[i], visitor);
    }
}

void ExpandBoundsPoint(const Afire::Vector3& point, Afire::Vector3& bmin, Afire::Vector3& bmax, bool& any) noexcept {
    if (!any) {
        bmin = point;
        bmax = point;
        any = true;
        return;
    }
    bmin.x = std::min(bmin.x, point.x);
    bmin.y = std::min(bmin.y, point.y);
    bmin.z = std::min(bmin.z, point.z);
    bmax.x = std::max(bmax.x, point.x);
    bmax.y = std::max(bmax.y, point.y);
    bmax.z = std::max(bmax.z, point.z);
}

void ExpandBoundsWithLocalBox(
        const Afire::Matrix4& worldMatrix,
        const Afire::Vector3& localMin,
        const Afire::Vector3& localMax,
        Afire::Vector3& bmin,
        Afire::Vector3& bmax,
        bool& any) noexcept {
    const Afire::Vector3 corners[8] = {
            {localMin.x, localMin.y, localMin.z},
            {localMax.x, localMin.y, localMin.z},
            {localMin.x, localMax.y, localMin.z},
            {localMax.x, localMax.y, localMin.z},
            {localMin.x, localMin.y, localMax.z},
            {localMax.x, localMin.y, localMax.z},
            {localMin.x, localMax.y, localMax.z},
            {localMax.x, localMax.y, localMax.z},
    };
    for (const Afire::Vector3& corner : corners) {
        ExpandBoundsPoint(worldMatrix.TransformPoint(corner), bmin, bmax, any);
    }
}

[[nodiscard]] bool TryComputeSubtreeWorldBounds(Afire::GameObject& root, Afire::Vector3& bmin, Afire::Vector3& bmax) {
    bool any = false;
    VisitObjectTree(&root, [&](Afire::GameObject& object) {
        const Afire::Matrix4 worldMatrix = object.GetWorldMatrix();
        if (const Afire::MeshComponent* meshComp = object.GetComponent<Afire::MeshComponent>()) {
            if (const Afire::SharedPtr<Afire::Mesh>& mesh = meshComp->GetMesh()) {
                Afire::Vector3 localMin{};
                Afire::Vector3 localMax{};
                if (mesh->TryComputeAxisAlignedBounds(localMin, localMax)) {
                    ExpandBoundsWithLocalBox(worldMatrix, localMin, localMax, bmin, bmax, any);
                }
            }
        }
    });
    return any;
}

void FitPivotToGround(Afire::GameObject& pivot, const float targetExtentM) {
    Afire::TransformComponent* tr = pivot.GetComponent<Afire::TransformComponent>();
    if (tr == nullptr) {
        return;
    }
    tr->SetUniformScale(1.0F);
    tr->SetTranslation(Afire::Vector3::Zero);

    Afire::Vector3 bmin{};
    Afire::Vector3 bmax{};
    if (!TryComputeSubtreeWorldBounds(pivot, bmin, bmax)) {
        return;
    }
    const float maxExt = std::max({bmax.x - bmin.x, bmax.y - bmin.y, bmax.z - bmin.z});
    float uniformScale = 1.0F;
    if (maxExt > 1.0e-4F) {
        uniformScale = targetExtentM / maxExt;
    }
    constexpr float kGroundClearance = 0.02F;
    tr->SetUniformScale(uniformScale);
    tr->SetTranslation({0.0F, -bmin.y * uniformScale + kGroundClearance, 0.0F});
}

}  // namespace

bool TimeOfDayDemo::TryPlaceCar(
        Afire::GameWorld& w,
        const char* relativePath,
        const Afire::Vector3& pos,
        const float yawRadians,
        const float targetMaxExtentM) {
    char pathBuf[768]{};
    if (!TryResolveModelPath(relativePath, pathBuf, sizeof(pathBuf))) {
        return false;
    }

    Afire::GameObject* go = w.Entities().Create();
    go->GetName() = Afire::Utf8String("Lantern");

    Afire::TransformComponent* tr = go->AddComponent<Afire::TransformComponent>();
    tr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, yawRadians));
    tr->SetTranslation(pos);

    if (!Afire::GltfAssetBinder::BindFromPath(*go, pathBuf, Afire::SceneMeshSlot::Custom, Afire::Vector3::One)) {
        w.DestroyGameObject(go);
        return false;
    }

    FitPivotToGround(*go, targetMaxExtentM);
    if (tr != nullptr) {
        const Afire::Vector3 grounded = tr->GetLocalTransform().translation;
        tr->SetTranslation({pos.x + grounded.x, grounded.y, pos.z + grounded.z});
    }

    roots.PushBack(go);
    return true;
}

void TimeOfDayDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context) {
    roots.Clear();
    carLoaded = false;
    cycleClockSeconds = 0.32F;
    cycleDurationSeconds = 90.0F;
    timeSpeed = 1.0F;
    animateTime = true;

    groundAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("TodGround"));
    *groundAsset = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent);

    groundObject = w.Entities().Create();
    groundObject->GetName() = Afire::Utf8String("Ground");
    groundObject->AddComponent<Afire::TransformComponent>();
    groundObject->AddComponent<Afire::MeshComponent>(
            groundAsset, Afire::SceneMeshSlot::GroundPlane, Afire::Vector3{0.38F, 0.42F, 0.34F});
    roots.PushBack(groundObject);

    carLoaded = TryPlaceCar(w, "/models/Lantern.glb", {0.0F, 0.0F, 0.0F}, 0.0F, 2.2F);

    Afire::GameObject* driverGo = w.Entities().Create();
    driverGo->GetName() = Afire::Utf8String("TodDriver");
    timeDriver = driverGo->AddComponent<Afire::TimeOfDayDriverComponent>();
    timeDriver->SetDayLengthSeconds(cycleDurationSeconds);
    timeDriver->SetTimeOfDay(cycleClockSeconds / cycleDurationSeconds);
    timeDriver->SetLooping(false);
    roots.PushBack(driverGo);

    Afire::GameObject* fogGo = w.Entities().Create();
    fogGo->GetName() = Afire::Utf8String("TodFogVolume");
    fogGo->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 2.0F, 0.0F});
    fogVolume = fogGo->AddComponent<Afire::FogVolumeComponent>();
    fogVolume->SetHalfExtents({14.0F, 5.0F, 14.0F});
    fogVolume->SetFogDensity(0.028F);
    fogVolume->SetFogColor({0.62F, 0.68F, 0.78F});
    roots.PushBack(fogGo);

    Afire::GameObject* postGo = w.Entities().Create();
    postGo->GetName() = Afire::Utf8String("TodPostVolume");
    postGo->AddComponent<Afire::TransformComponent>()->SetTranslation({0.0F, 2.0F, 0.0F});
    postVolume = postGo->AddComponent<Afire::PostProcessVolumeComponent>();
    postVolume->SetHalfExtents({10.0F, 4.0F, 10.0F});
    postVolume->SetSsaoEnabled(true);
    postVolume->SetExposure(1.12F);
    roots.PushBack(postGo);

    ssaoEnabled = true;
    hudDetailClock = 0.0F;
    hudDetailDirty = true;
    helpHud.Mount(w, "Time of day");
    helpHud.SetControlHints("SPACE pause | +/- speed | R dawn | O SSAO | F1 fly");
    if (!carLoaded) {
        helpHud.SetDetail("Lantern.glb missing — expected at assets/models/Lantern.glb");
    }

    context.GetInput().SetCursorCaptured(true);
    camera.position = {3.2F, 2.6F, 10.5F};
    camera.SnapLookAt({0.0F, 0.55F, 0.0F});
}

void TimeOfDayDemo::Unload(Afire::GameWorld& w) {
    helpHud.Unmount(w);
    for (std::size_t i = 0; i < roots.GetSize(); ++i) {
        if (roots[i] != nullptr) {
            w.DestroyGameObject(roots[i]);
        }
    }
    roots.Clear();
    carLoaded = false;
    groundObject = nullptr;
    timeDriver = nullptr;
    fogVolume = nullptr;
    postVolume = nullptr;
}

Afire::Vector3 TimeOfDayDemo::ComputeProceduralSkyClearColor(const float normalizedTime) const noexcept {
    const ResolvedSceneLighting resolved = ResolveSceneLightingFromParams(
            SceneLightingProfile::Outdoor,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            0.0F,
            true,
            true,
            true,
            true,
            true,
            normalizedTime);
    return {
            std::min(resolved.ambient.skyColor.x * 2.2F, 1.0F),
            std::min(resolved.ambient.skyColor.y * 2.2F, 1.0F),
            std::min(resolved.ambient.skyColor.z * 2.2F, 1.0F)};
}

void TimeOfDayDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context) {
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
    if (in.IsKeyPressedThisFrame(GLFW_KEY_SPACE)) {
        animateTime = !animateTime;
        hudDetailDirty = true;
    }
    if (in.IsKeyPressedThisFrame(GLFW_KEY_EQUAL) || in.IsKeyPressedThisFrame(GLFW_KEY_KP_ADD)) {
        timeSpeed = std::min(timeSpeed * 1.35F, 8.0F);
        hudDetailDirty = true;
    }
    if (in.IsKeyPressedThisFrame(GLFW_KEY_MINUS) || in.IsKeyPressedThisFrame(GLFW_KEY_KP_SUBTRACT)) {
        timeSpeed = std::max(timeSpeed / 1.35F, 0.15F);
        hudDetailDirty = true;
    }
    if (in.IsKeyPressedThisFrame(GLFW_KEY_R)) {
        cycleClockSeconds = 0.35F * cycleDurationSeconds;
        hudDetailDirty = true;
    }
    if (in.IsKeyPressedThisFrame(GLFW_KEY_O)) {
        ssaoEnabled = !ssaoEnabled;
        if (postVolume != nullptr) {
            postVolume->SetSsaoEnabled(ssaoEnabled);
        }
        hudDetailDirty = true;
    }

    if (animateTime) {
        cycleClockSeconds += timing.deltaTimeSeconds * timeSpeed;
        hudDetailClock += timing.deltaTimeSeconds;
    }
    const float timeNorm = Wrap01(cycleClockSeconds / cycleDurationSeconds);
    if (timeDriver != nullptr) {
        timeDriver->SetTimeOfDay(timeNorm);
    }
    if (hudDetailDirty || (animateTime && hudDetailClock >= 0.35F)) {
        hudDetailClock = 0.0F;
        hudDetailDirty = false;
        RefreshHudDetail(timeNorm);
    }
    helpHud.Update(timing, context);
}

void TimeOfDayDemo::RefreshHudDetail(const float timeNorm) noexcept {
    char detail[200]{};
    if (!carLoaded) {
        std::snprintf(
                detail,
                sizeof(detail),
                "Lantern.glb missing | %s | t=%.2f | %.0fs cycle | %.1fx | SSAO %s",
                TimeOfDayPhaseLabel(timeNorm),
                static_cast<double>(timeNorm),
                static_cast<double>(cycleDurationSeconds),
                static_cast<double>(timeSpeed),
                ssaoEnabled ? "on" : "off");
    } else {
        std::snprintf(
                detail,
                sizeof(detail),
                "%s | t=%.2f | %.0fs cycle | %.1fx | SSAO %s",
                TimeOfDayPhaseLabel(timeNorm),
                static_cast<double>(timeNorm),
                static_cast<double>(cycleDurationSeconds),
                static_cast<double>(timeSpeed),
                ssaoEnabled ? "on" : "off");
    }
    helpHud.SetDetail(detail);
}

void TimeOfDayDemo::Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context) {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;

    const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(
            Afire::DegreesToRadians(kTimeOfDayDemoFovYDeg), aspect, 0.12F, 400.0F);
    const Afire::Matrix4 view = camera.ViewMatrix();
    const Afire::Matrix4 viewProj = proj * view;

    const float timeNorm = Wrap01(cycleClockSeconds / cycleDurationSeconds);

    Afire::SceneRenderParams params{};
    params.lightingProfile = SceneLightingProfile::Outdoor;
    params.useTimeOfDay = true;
    params.timeOfDay = timeDriver != nullptr ? timeDriver->GetTimeOfDay() : timeNorm;
    params.directionalShadowsEnabled = true;
    params.shadowDepthSampleFlipV = true;
    params.iblEnabled = true;
    params.iblIntensity = 0.85F;
    params.ssaoEnabled = ssaoEnabled;
    // Procedural clear-color sky (TerrainDemo-style). Time-of-day tints the horizon via lighting only.
    params.worldClearColorEnabled = true;
    params.worldClearColor = ComputeProceduralSkyClearColor(params.timeOfDay);

    Afire::LitSceneSubmitOptions litOptions{};
    litOptions.WithDirectionalLight(
                    Afire::Vector3{0.35F, 0.88F, 0.48F}.Normalized(),
                    Afire::Vector3{1.0F, 0.98F, 0.92F},
                    0.95F)
            .WithAmbient(Afire::Vector3{0.42F, 0.52F, 0.38F})
            .WithSceneTime(static_cast<float>(cycleClockSeconds))
            .WithSceneForCulling(&scene);
    world.Rendering().FillLit(context, viewProj, camera.position, litOptions, params);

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

}  // namespace Afire
