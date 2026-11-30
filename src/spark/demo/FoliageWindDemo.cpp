#include "spark/demo/FoliageWindDemo.hpp"

#include "spark/config.hpp"
#include "spark/engine/IInput.hpp"
#include "spark/scene/foliage/GrassFoliageAlbedoTexture.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/foliage/FoliageInstancedMeshComponent.hpp"
#include "spark/ecs/components/foliage/WindEnvironmentComponent.hpp"
#include "spark/ecs/components/rendering/MaterialComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/ecs/components/rendering/MeshLodComponent.hpp"
#include "spark/ecs/components/rendering/RigidMeshInstancedBatchComponent.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/scene/lod/MeshLodLevel.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"
#include "spark/render/scene/SceneGroundExtent.hpp"
#include "spark/scene/foliage/GrassBladeMesh.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/scene/texture/Texture2D.hpp"

#include <GLFW/glfw3.h>

namespace Spark {

namespace {

/** Very dense meadow + clumpy scatter (32768 global foliage cap). */
constexpr float kMeadowNearHalfExtent = 17.5F;
constexpr float kGrassNearSpacing = 0.158F;
constexpr float kGrassMidHalfExtent = 21.5F;
constexpr float kGrassMidSpacing = 0.5F;
constexpr float kGrassFarHalfExtent = 28.5F;
constexpr float kGrassFarSpacing = 0.74F;
constexpr float kGrassScatterSkipNear = 0.001F;
constexpr float kGrassScatterSkipMid = 0.014F;
constexpr float kGrassScatterSkipFar = 0.032F;

void SetupDemoCamera(FlyCamera& flyCamera) noexcept {
    flyCamera.moveSpeed = 5.0F;
    flyCamera.position = {kMeadowNearHalfExtent * 0.55F, 1.85F, kMeadowNearHalfExtent * 1.05F};
    flyCamera.SnapLookAt({0.0F, 0.35F, 0.0F});
}

}  // namespace

void FoliageWindDemo::Load(GameWorld& world, IEngineContext& context) {
    (void)context;
    roots.Clear();
    sceneTime = 0.0F;
    SetupDemoCamera(camera);

    world.GetWindSubsystem().Reset();

    SharedPtr<Mesh> groundRef = MakeShared<Mesh>(Utf8String("FoliageWindGroundRef"));
    *groundRef = Mesh::CreateGroundPlane(kSceneGroundHalfExtent, kGrassFarHalfExtent * 2.0F);
    world.Assets().RegisterMesh(groundRef, "spark/demo/foliage_wind_ground");

    GameObject* groundObject = world.Entities().Create();
    groundObject->GetName() = Utf8String("Ground");
    TransformComponent* groundTr = groundObject->AddComponent<TransformComponent>();
    const float groundScale = kGrassFarHalfExtent / kSceneGroundHalfExtent;
    groundTr->SetUniformScale(groundScale);
    groundObject->AddComponent<MeshComponent>(groundRef, SceneMeshSlot::GroundPlane, Vector3{0.32F, 0.38F, 0.28F});
    if (MaterialComponent* groundMat = groundObject->AddComponent<MaterialComponent>()) {
        groundMat->SetTint({0.32F, 0.38F, 0.28F});
        groundMat->SetRoughness(0.92F);
    }
    roots.PushBack(groundObject);

    windEnvironmentObject = world.Entities().Create();
    windEnvironmentObject->GetName() = Utf8String("WindEnvironment");
    windEnvironmentObject->AddComponent<TransformComponent>();
    WindEnvironmentComponent* windEnv = windEnvironmentObject->AddComponent<WindEnvironmentComponent>();
    WindSettings settings{};
    settings.SetEnabled(true);
    settings.SetDirectionWorld({0.85F, 0.0F, 0.35F});
    settings.SetBaseSpeedMetersPerSecond(1.35F);
    settings.SetGustAmplitude(0.5F);
    settings.SetGustFrequencyHertz(0.19F);
    settings.SetTurbulence(0.32F);
    windEnv->GetSettings() = settings;
    roots.PushBack(windEnvironmentObject);

    SharedPtr<Mesh> bladeMesh = GrassBladeMesh::CreateSharedBladeMesh();
    world.Assets().RegisterMesh(bladeMesh, "spark/demo/grass_blade");

    SharedPtr<Texture2D> grassTex = GrassFoliageAlbedoTexture::CreateSharedBladeAlbedo();
    world.Assets().RegisterTexture(grassTex, "spark/demo/foliage_wind_grass_albedo");

    GameObject* field = world.Entities().Create();
    field->GetName() = Utf8String("GrassField");
    TransformComponent* fieldTr = field->AddComponent<TransformComponent>();
    fieldTr->SetTranslation({0.0F, 0.0F, 0.0F});
    FoliageInstancedMeshComponent* foliageNear = field->AddComponent<FoliageInstancedMeshComponent>();
    foliageNear->SetBladeMesh(bladeMesh);
    foliageNear->SetAlbedoTexture(grassTex);
    foliageNear->SetAlbedoTint({0.52F, 0.92F, 0.38F});
    foliageNear->SetWindBendScale(0.32F);
    foliageNear->SetAlphaCutoff(0.42F);
    foliageNear->SetScatterSkipFraction(kGrassScatterSkipNear);
    foliageNear->ConfigureGridWithinSquare(kMeadowNearHalfExtent, kGrassNearSpacing, 0.18F);
    roots.PushBack(field);

    GameObject* grassMid = world.Entities().Create();
    grassMid->GetName() = Utf8String("GrassFieldMidLod");
    grassMid->AddComponent<TransformComponent>();
    FoliageInstancedMeshComponent* foliageMid = grassMid->AddComponent<FoliageInstancedMeshComponent>();
    foliageMid->SetBladeMesh(bladeMesh);
    foliageMid->SetAlbedoTexture(grassTex);
    foliageMid->SetAlbedoTint({0.48F, 0.86F, 0.35F});
    foliageMid->SetWindBendScale(0.24F);
    foliageMid->SetAlphaCutoff(0.45F);
    foliageMid->SetScatterSkipFraction(kGrassScatterSkipMid);
    foliageMid->ConfigureGridWithinSquare(kGrassMidHalfExtent, kGrassMidSpacing, 0.2F);
    roots.PushBack(grassMid);

    GameObject* grassFar = world.Entities().Create();
    grassFar->GetName() = Utf8String("GrassFieldFarLod");
    grassFar->AddComponent<TransformComponent>();
    FoliageInstancedMeshComponent* foliageFar = grassFar->AddComponent<FoliageInstancedMeshComponent>();
    foliageFar->SetBladeMesh(bladeMesh);
    foliageFar->SetAlbedoTexture(grassTex);
    foliageFar->SetAlbedoTint({0.42F, 0.78F, 0.3F});
    foliageFar->SetWindBendScale(0.17F);
    foliageFar->SetAlphaCutoff(0.48F);
    foliageFar->SetScatterSkipFraction(kGrassScatterSkipFar);
    foliageFar->ConfigureGridWithinSquare(kGrassFarHalfExtent, kGrassFarSpacing, 0.22F);
    roots.PushBack(grassFar);

    GameObject* pebbles = world.Entities().Create();
    pebbles->GetName() = Utf8String("MeadowPebblesInstanced");
    if (TransformComponent* pebbleTr = pebbles->AddComponent<TransformComponent>()) {
        pebbleTr->SetTranslation({0.0F, -0.03F, 0.0F});
        pebbleTr->SetUniformScale(0.14F);
    }
    pebbles->AddComponent<MeshComponent>(SharedPtr<Mesh>{}, SceneMeshSlot::UnitCube, Vector3{0.38F, 0.36F, 0.34F});
    if (MaterialComponent* pebbleMat = pebbles->AddComponent<MaterialComponent>()) {
        pebbleMat->SetTint({0.38F, 0.36F, 0.34F});
        pebbleMat->SetMetallic(0.05F);
        pebbleMat->SetRoughness(0.88F);
    }
    auto* pebbleBatch = pebbles->AddComponent<RigidMeshInstancedBatchComponent>();
    pebbleBatch->ConfigureGrid(34, 34, 1.05F);
    if (MeshLodComponent* pebbleLod = pebbles->AddComponent<MeshLodComponent>()) {
        pebbleLod->SetHorizontalDistance(true);
        pebbleLod->SetHysteresisMeters(2.5F);
        MeshLodLevel nearPebbles{};
        nearPebbles.minDistance = 0.0F;
        nearPebbles.meshSlot = SceneMeshSlot::UnitCube;
        pebbleLod->GetLevels().PushBack(nearPebbles);
        MeshLodLevel farPebbles{};
        farPebbles.minDistance = 32.0F;
        farPebbles.culled = true;
        pebbleLod->GetLevels().PushBack(farPebbles);
    }
    roots.PushBack(pebbles);

    helpHud.Mount(world, "Foliage wind meadow");
    helpHud.SetControlHints("O toggle wind | +/- wind speed | F1 mouse | WASD fly");
    helpHud.SetDetail("Very dense clumpy meadow · near/mid/far · pebbles + mesh LOD");
    context.GetInput().SetCursorCaptured(true);
}

void FoliageWindDemo::Unload(GameWorld& world) {
    for (std::size_t i = 0; i < roots.GetSize(); ++i) {
        if (roots[i] != nullptr) {
            world.DestroyGameObject(roots[i]);
        }
    }
    roots.Clear();
    windEnvironmentObject = nullptr;
    world.GetWindSubsystem().Reset();
    helpHud.Unmount(world);
}

void FoliageWindDemo::Simulate(const FrameTiming& timing, IEngineContext& context) {
    sceneTime += timing.deltaTimeSeconds;
    IInput& input = context.GetInput();
    if (input.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
        input.SetCursorCaptured(!input.IsCursorCaptured());
    }
    camera.ProcessMovement(input, timing.deltaTimeSeconds);
    const float mouseDx = input.GetMouseDeltaX();
    const float mouseDy = input.GetMouseDeltaY();
    if (input.IsCursorCaptured()) {
        camera.AddLook(mouseDx, mouseDy);
    }

    if (windEnvironmentObject != nullptr) {
        WindEnvironmentComponent* wind = windEnvironmentObject->GetComponent<WindEnvironmentComponent>();
        if (wind != nullptr) {
            WindSettings& settings = wind->GetSettings();
            if (input.IsKeyPressedThisFrame(GLFW_KEY_O)) {
                settings.SetEnabled(!settings.IsEnabled());
            }
            if (input.IsKeyDown(GLFW_KEY_EQUAL) || input.IsKeyDown(GLFW_KEY_KP_ADD)) {
                settings.SetBaseSpeedMetersPerSecond(
                        settings.GetBaseSpeedMetersPerSecond() + 0.9F * timing.deltaTimeSeconds);
            }
            if (input.IsKeyDown(GLFW_KEY_MINUS) || input.IsKeyDown(GLFW_KEY_KP_SUBTRACT)) {
                const float next = settings.GetBaseSpeedMetersPerSecond() - 0.9F * timing.deltaTimeSeconds;
                settings.SetBaseSpeedMetersPerSecond(next > 0.0F ? next : 0.0F);
            }
        }
    }
    helpHud.Update(timing, context);
}

void FoliageWindDemo::Render(Scene& /*scene*/, GameWorld& world, IEngineContext& context) {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
    const Matrix4 proj = Matrix4::PerspectiveVulkan(DegreesToRadians(60.0F), aspect, 0.08F, 240.0F);
    const Matrix4 view = camera.ViewMatrix();
    const Matrix4 viewProj = proj * view;

    LitSceneSubmitOptions options{};
    options.lightDirectionWorld = Vector3{0.42F, 0.86F, 0.28F}.Normalized();
    options.lightColor = {1.0F, 0.98F, 0.92F};
    options.lightIntensity = 1.0F;
    options.ambientColor = {0.08F, 0.1F, 0.12F};
    options.enableParticles = false;
    options.sceneTimeSeconds = sceneTime;

    SceneRenderParams params{};
    world.Rendering().FillLit(context, viewProj, camera.position, options, params);
    params.lightingProfile = SceneLightingProfile::Outdoor;
    params.worldClearColorEnabled = true;
    params.worldClearColor = {0.55F, 0.74F, 0.95F};
    params.directionalShadowsEnabled = true;
    params.ssaoEnabled = true;

    helpHud.PatchSceneRenderParams(params, world);
    params.Sanitize();
    context.SetSceneRenderParams(params);
}

}  // namespace Spark
