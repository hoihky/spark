#include "afire/demo/ThreeDDemo.hpp"
#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"

#include "afire/ecs/components/animation/Character3DAnimFsmComponent.hpp"
#include "afire/ecs/components/rendering/BillboardComponent.hpp"
#include "afire/ecs/components/rendering/DecalProjectorComponent.hpp"
#include "afire/ecs/components/world/SceneSpatialPolicyComponent.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"

namespace Afire {

void ThreeDDemo::RequestGltfAssets(Afire::GameWorld& world) noexcept {
    Afire::Utf8String helmetPath(AFIRE_ASSETS_DIR);
    helmetPath.AppendUtf8("/models/DamagedHelmet.glb");
    world.Assets().RequestGltf(helmetPath.CStr());

    Afire::Utf8String sheenChairPath(AFIRE_ASSETS_DIR);
    sheenChairPath.AppendUtf8("/models/SheenChair.glb");
    world.Assets().RequestGltf(sheenChairPath.CStr());

    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    world.Assets().RequestSkinnedGltf(foxPath.CStr());
}

void ThreeDDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context)
{
        loadedWorld = &w;
        roots.Clear();
        roots.Reserve(48);

        unitCubeAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("UnitCube"));
        *unitCubeAsset = Afire::Mesh::CreateUnitCube();
        w.Assets().RegisterMesh(unitCubeAsset, "afire/demo/unit_cube");

        groundAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("Ground"));
        *groundAsset = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent);
        w.Assets().RegisterMesh(groundAsset, "afire/demo/ground");

        checkerTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("DemoGroundTex"));
        if (!DemoAssets::TryLoadGroundDirtTexture(*checkerTex)) {
            *checkerTex = Afire::Texture2D::CreateCheckerboard(
                    256,
                    32,
                    Afire::Vector3{0.92F, 0.86F, 0.72F},
                    Afire::Vector3{0.25F, 0.35F, 0.55F});
            checkerTex->GetName() = Afire::Utf8String("DemoCheckerFallback");
        }
        w.Assets().RegisterTexture(checkerTex, "afire/demo/checker");

        brickTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("BrickPattern"));
        if (!DemoAssets::TryLoadBrickTexture(*brickTex)) {
            *brickTex = Afire::Texture2D::CreateBrickPattern(256, 256);
            w.Assets().RegisterTexture(brickTex, "afire/demo/brick_fallback");
        } else {
            w.Assets().RegisterTexture(brickTex, "afire/demo/bricks");
        }

        groundObject = w.Entities().Create();
        groundObject->GetName() = Afire::Utf8String("Ground");
        groundObject->AddComponent<Afire::TransformComponent>();
        groundObject->AddComponent<Afire::MeshComponent>(
                groundAsset, Afire::SceneMeshSlot::GroundPlane, Afire::Vector3{0.58F, 0.6F, 0.64F});
        groundObject->AddComponent<Afire::SceneSpatialPolicyComponent>(
                Afire::ScenePartitionKind::BoundingVolumeHierarchy);
        roots.PushBack(groundObject);

        cubeObject = w.Entities().Create();
        cubeObject->GetName() = Afire::Utf8String("Cube");
        {
            Afire::TransformComponent* tr = cubeObject->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation({0.0F, kCubeScale, 0.0F});
            tr->SetUniformScale(kCubeScale);
        }
        cubeObject->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.75F, 0.42F, 0.32F});
        constexpr float kCollideRadius = kCubeScale * 1.75F;
        cubeObject->AddComponent<Afire::CollisionComponent>(kCollideRadius, Afire::Vector3::Zero);
        if (Afire::MaterialComponent* emMat = cubeObject->AddComponent<Afire::MaterialComponent>()) {
            emMat->SetEmissive({0.95F, 0.48F, 0.1F}, 2.4F);
            emMat->SetRoughness(0.35F);
        }
        roots.PushBack(cubeObject);

        Afire::SharedPtr<Afire::Mesh> billboardMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("DemoBillboard"));
        *billboardMesh = Afire::Mesh::CreateSkyBillboardPlane(0.55F, 0.55F);
        Afire::GameObject* billboardMarker = w.Entities().Create();
        billboardMarker->GetName() = Afire::Utf8String("BillboardMarker");
        {
            Afire::TransformComponent* tr = billboardMarker->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation({0.0F, 1.65F, 3.2F});
        }
        billboardMarker->AddComponent<Afire::MeshComponent>(
                billboardMesh, Afire::SceneMeshSlot::Custom, Afire::Vector3{0.2F, 0.95F, 0.35F});
        if (Afire::MaterialComponent* bm = billboardMarker->AddComponent<Afire::MaterialComponent>()) {
            bm->SetEmissive({0.35F, 1.0F, 0.45F}, 3.5F);
            bm->SetRoughness(0.2F);
        }
        Afire::BillboardComponent* billboard = billboardMarker->AddComponent<Afire::BillboardComponent>();
        billboard->SetMode(Afire::BillboardMode::YAxisLocked);
        roots.PushBack(billboardMarker);

        Afire::GameObject* decalGo = w.Entities().Create();
        decalGo->GetName() = Afire::Utf8String("GroundDecal");
        {
            Afire::TransformComponent* tr = decalGo->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation({0.0F, 0.02F, 0.0F});
            tr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitX, Afire::HalfPi));
        }
        Afire::DecalProjectorComponent* decal = decalGo->AddComponent<Afire::DecalProjectorComponent>();
        decal->SetTexture(checkerTex);
        decal->SetSize({2.4F, 2.4F, 0.35F});
        decal->SetOpacity(0.72F);
        roots.PushBack(decalGo);

        Afire::GameObject* texturedCube = w.Entities().Create();
        texturedCube->GetName() = Afire::Utf8String("TexturedCube");
        {
            Afire::TransformComponent* tr = texturedCube->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation({3.0F, kCubeScale, 0.0F});
            tr->SetUniformScale(kCubeScale);
        }
        texturedCube->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{1.0F, 1.0F, 1.0F});
        if (Afire::MaterialComponent* chk = texturedCube->AddComponent<Afire::MaterialComponent>(
                    checkerTex, Afire::Vector3::One)) {
            chk->SetMetallic(0.04F);
            chk->SetRoughness(0.22F);
        }
        roots.PushBack(texturedCube);

        Afire::GameObject* brickCube = w.Entities().Create();
        brickCube->GetName() = Afire::Utf8String("BrickCube");
        {
            Afire::TransformComponent* tr = brickCube->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation({-3.0F, kCubeScale, 0.0F});
            tr->SetUniformScale(kCubeScale);
        }
        brickCube->AddComponent<Afire::MeshComponent>(
                unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{1.0F, 1.0F, 1.0F});
        if (Afire::MaterialComponent* br = brickCube->AddComponent<Afire::MaterialComponent>(
                    brickTex, Afire::Vector3::One)) {
            br->SetMetallic(0.0F);
            br->SetRoughness(0.88F);
        }
        roots.PushBack(brickCube);

        RequestGltfAssets(w);

        Afire::Utf8String helmetPath(AFIRE_ASSETS_DIR);
        helmetPath.AppendUtf8("/models/DamagedHelmet.glb");
        pendingGltfLoads.PushBack(PendingGltfLoad{helmetPath, PendingGltfKind::Hero, false});

        Afire::Utf8String sheenChairPath(AFIRE_ASSETS_DIR);
        sheenChairPath.AppendUtf8("/models/SheenChair.glb");
        pendingGltfLoads.PushBack(PendingGltfLoad{sheenChairPath, PendingGltfKind::Chair, false});

        Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
        foxPath.AppendUtf8("/models/Fox.glb");
        pendingGltfLoads.PushBack(PendingGltfLoad{foxPath, PendingGltfKind::Fox, false});

        PollPendingGltfLoads(w);

        auto addPointLight = [this, &w](Afire::Vector3 pos, Afire::Vector3 color, float intensity, float range) {
            Afire::GameObject* light = w.Entities().Create();
            light->GetName() = Afire::Utf8String("PointLight");
            Afire::TransformComponent* tr = light->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation(pos);
            light->AddComponent<Afire::PointLightComponent>(color, intensity, range)->SetCastsShadow(true);
            roots.PushBack(light);
        };
        addPointLight({2.2F, 3.8F, 5.5F}, {0.35F, 0.72F, 1.0F}, 4.5F, 19.0F);
        addPointLight({-6.5F, 2.2F, -1.5F}, {1.0F, 0.32F, 0.18F}, 3.8F, 15.0F);
        addPointLight({0.0F, 5.8F, -4.2F}, {0.85F, 0.92F, 0.45F}, 3.0F, 23.0F);

        context.GetInput().SetCursorCaptured(true);
        camera.position = {10.5F, 6.5F, 16.0F};
        camera.SnapLookAt({1.1F, 1.15F, 2.0F});

        helpHud.Mount(w, "3D showcase");
        helpHud.SetControlHints("F1 mouse capture · WASD fly");
        helpHud.SetDetail("BVH · Billboard · DecalProjector · glTF loading");
    }

void ThreeDDemo::Unload(Afire::GameWorld& w)
{
        helpHud.Unmount(w);
        for (std::size_t i = 0; i < roots.GetSize(); ++i) {
            if (roots[i] != nullptr) {
                w.DestroyGameObject(roots[i]);
            }
        }
        roots.Clear();
        groundObject = nullptr;
        cubeObject = nullptr;
        pendingGltfLoads.Clear();
        loadedWorld = nullptr;
    }

void ThreeDDemo::SpawnHero(
        Afire::GameWorld& w,
        const Afire::GltfAsset& asset,
        const Afire::Utf8String& path) {
    bool usedHelmetGltf = static_cast<bool>(asset.mesh);
    if (usedHelmetGltf) {
        heroMeshAsset = asset.mesh;
    } else {
        heroMeshAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("SimpleCar"));
        *heroMeshAsset = Afire::Mesh::CreateSimpleCar();
        w.Assets().RegisterMesh(heroMeshAsset, "afire/demo/simple_car");
        std::println(
                std::cerr,
                "Afire: DamagedHelmet.glb not loaded from {} — using procedural SimpleCar fallback",
                path.CStr());
    }

    Afire::GameObject* heroObject = w.Entities().Create();
    heroObject->GetName() = Afire::Utf8String(usedHelmetGltf ? "DamagedHelmet" : "SimpleCar");
    Afire::Vector3 heroMin{};
    Afire::Vector3 heroMax{};
    float heroUniformScale = usedHelmetGltf ? 2.8F : 1.35F;
    if (heroMeshAsset->TryComputeAxisAlignedBounds(heroMin, heroMax)) {
        const float dx = heroMax.x - heroMin.x;
        const float dy = heroMax.y - heroMin.y;
        const float dz = heroMax.z - heroMin.z;
        const float maxExt = std::max({dx, dy, dz});
        if (maxExt > 1.0e-4F) {
            heroUniformScale = 2.4F / maxExt;
        }
    }
    {
        Afire::TransformComponent* tr = heroObject->AddComponent<Afire::TransformComponent>();
        tr->SetUniformScale(heroUniformScale);
        constexpr float kGroundClearance = 0.12F;
        const float yOnGround = -heroMin.y * heroUniformScale + kGroundClearance;
        tr->SetTranslation({6.0F, yOnGround, 0.0F});
    }
    Afire::GltfAssetBinder::BindRigidMesh(
            *heroObject,
            usedHelmetGltf ? asset : Afire::GltfAsset{.mesh = heroMeshAsset},
            Afire::SceneMeshSlot::Custom,
            Afire::Vector3{usedHelmetGltf ? 1.0F : 0.92F, usedHelmetGltf ? 1.0F : 0.18F,
                           usedHelmetGltf ? 1.0F : 0.12F},
            usedHelmetGltf ? path.CStr() : nullptr);
    std::println(
            std::cerr,
            "Afire: {} — {} vertices, {} indices, {} submeshes",
            usedHelmetGltf ? "Khronos DamagedHelmet" : "procedural SimpleCar",
            heroMeshAsset->GetVertices().GetSize(),
            heroMeshAsset->GetIndices().GetSize(),
            heroMeshAsset->GetSubmeshes().GetSize());
    roots.PushBack(heroObject);
}

void ThreeDDemo::SpawnChair(Afire::GameWorld& w, const Afire::GltfAsset& asset, const Afire::Utf8String& path) {
    if (!asset.mesh) {
        return;
    }
    chairMeshAsset = asset.mesh;
    Afire::GameObject* chairObject = w.Entities().Create();
    chairObject->GetName() = Afire::Utf8String("SheenChair");
    Afire::Vector3 chairMin{};
    Afire::Vector3 chairMax{};
    float chairUniformScale = 1.9F;
    if (chairMeshAsset->TryComputeAxisAlignedBounds(chairMin, chairMax)) {
        const float dx = chairMax.x - chairMin.x;
        const float dy = chairMax.y - chairMin.y;
        const float dz = chairMax.z - chairMin.z;
        const float maxExt = std::max({dx, dy, dz});
        if (maxExt > 1.0e-4F) {
            chairUniformScale = 2.15F / maxExt;
        }
    }
    {
        Afire::TransformComponent* tr = chairObject->AddComponent<Afire::TransformComponent>();
        tr->SetUniformScale(chairUniformScale);
        constexpr float kGroundClearance = 0.12F;
        const float yOnGround = -chairMin.y * chairUniformScale + kGroundClearance;
        tr->SetTranslation({-4.25F, yOnGround, 4.0F});
        tr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, Afire::Pi * 1.35F));
    }
    Afire::GltfAssetBinder::BindRigidMesh(
            *chairObject, asset, Afire::SceneMeshSlot::Custom, Afire::Vector3{1.0F, 1.0F, 1.0F}, path.CStr());
    std::println(
            std::cerr,
            "Afire: Khronos SheenChair — {} vertices, {} indices, {} submeshes",
            chairMeshAsset->GetVertices().GetSize(),
            chairMeshAsset->GetIndices().GetSize(),
            chairMeshAsset->GetSubmeshes().GetSize());
    roots.PushBack(chairObject);
}

void ThreeDDemo::SpawnFox(Afire::GameWorld& w, const Afire::SkinnedGltfAsset& asset, const Afire::Utf8String& path) {
    if (!asset.mesh || !asset.skeleton) {
        return;
    }
    Afire::GameObject* foxObject = w.Entities().Create();
    foxObject->GetName() = Afire::Utf8String("FoxWalk");
    {
        Afire::TransformComponent* tr = foxObject->AddComponent<Afire::TransformComponent>();
        tr->SetUniformScale(0.032F);
        tr->SetTranslation({1.8F, 0.0F, 7.25F});
        tr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, Afire::Pi * 0.5F));
    }
    foxObject->AddComponent<Afire::SkinnedMeshComponent>(asset.mesh);
    Afire::Character3DAnimFsmComponent* foxFsm = foxObject->AddComponent<Afire::Character3DAnimFsmComponent>();
    foxObject->AddComponent<Afire::AnimatorComponent>(asset.skeleton, asset.walkClipIndex, 1.2F);
    foxFsm->ConfigureLocomotionFromSkeleton(*asset.skeleton, asset.walkClipIndex);
    foxFsm->SetWalkSpeedThreshold(0.25F);
    Afire::GltfAssetBinder::BindSkinnedMesh(*foxObject, asset, Afire::Vector3::One, path.CStr());
    std::println(
            std::cerr,
            "Afire: Khronos Fox — walk clip {}, {} joints, {} skinned verts, {} submeshes",
            asset.walkClipIndex,
            asset.skeleton->GetJointCount(),
            asset.mesh->GetVertices().GetSize(),
            asset.mesh->GetSubmeshes().GetSize());
    roots.PushBack(foxObject);
}

void ThreeDDemo::PollPendingGltfLoads(Afire::GameWorld& w) {
    for (std::size_t i = 0; i < pendingGltfLoads.GetSize(); ++i) {
        PendingGltfLoad& pending = pendingGltfLoads[i];
        if (pending.spawned) {
            continue;
        }
        if (pending.kind == PendingGltfKind::Fox) {
            Afire::SkinnedGltfAsset skinned{};
            if (!w.Assets().TryGetCachedSkinnedGltf(pending.path.CStr(), skinned)) {
                if (w.Assets().GetLoadState(pending.path.CStr(), Afire::AssetLoadJobKind::SkinnedGltf) ==
                    Afire::AssetLoadState::Failed) {
                    std::println(
                            std::cerr,
                            "Afire: Fox.glb failed to load from {}",
                            pending.path.CStr());
                    pending.spawned = true;
                }
                continue;
            }
            SpawnFox(w, skinned, pending.path);
            pending.spawned = true;
            continue;
        }

        Afire::GltfAsset asset{};
        if (!w.Assets().TryGetCachedGltf(pending.path.CStr(), asset)) {
            if (w.Assets().GetLoadState(pending.path.CStr(), Afire::AssetLoadJobKind::Gltf) ==
                Afire::AssetLoadState::Failed) {
                if (pending.kind == PendingGltfKind::Hero) {
                    SpawnHero(w, {}, pending.path);
                } else {
                    std::println(
                            std::cerr,
                            "Afire: glTF failed to load from {}",
                            pending.path.CStr());
                }
                pending.spawned = true;
            }
            continue;
        }
        if (pending.kind == PendingGltfKind::Hero) {
            SpawnHero(w, asset, pending.path);
        } else {
            SpawnChair(w, asset, pending.path);
        }
        pending.spawned = true;
    }
}

void ThreeDDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context)
{
        if (loadedWorld != nullptr) {
            PollPendingGltfLoads(*loadedWorld);
        }

        Afire::IInput& in = context.GetInput();
        if (in.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
            in.SetCursorCaptured(!in.IsCursorCaptured());
        }
        if (in.IsCursorCaptured()) {
            camera.AddLook(in.GetMouseDeltaX(), in.GetMouseDeltaY());
            camera.ProcessMovement(in, timing.deltaTimeSeconds);
        }

        cubeYawRadians =
                std::fmod(cubeYawRadians + timing.deltaTimeSeconds * kCubeSpinRadPerSec, Afire::TwoPi);
        if (cubeObject != nullptr) {
            if (Afire::TransformComponent* tr = cubeObject->GetComponent<Afire::TransformComponent>()) {
                tr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, cubeYawRadians));
            }
        }

        helpHud.Update(timing, context);
    }

void ThreeDDemo::Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context)
{
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;

        const Afire::Matrix4 proj =
                Afire::Matrix4::PerspectiveVulkan(Afire::DegreesToRadians(60.0F), aspect, 0.12F, 400.0F);
        const Afire::Matrix4 view = camera.ViewMatrix();
        const Afire::Matrix4 viewProj = proj * view;

        scene.SetSpatialPartitionKind(Afire::ScenePartitionKind::BoundingVolumeHierarchy);
        scene.ApplySpatialPolicyFromFirstMatchingObject();

        Afire::LitSceneSubmitOptions opts{};
        opts.WithDirectionalLight(
                        Afire::Vector3{0.35F, 0.88F, 0.32F}.Normalized(),
                        {1.0F, 0.95F, 0.88F},
                        0.95F)
                .WithAmbient({0.10F, 0.11F, 0.14F})
                .WithSceneForCulling(&scene);
        Afire::SceneRenderParams params{};
        world.Rendering().FillLit(context, viewProj, camera.position, opts, params);
        params.ssaoEnabled = true;
        Afire::PaintUiCanvases(world, params, fbW, fbH);
        helpHud.PatchSceneRenderParams(params, world);
        context.SetSceneRenderParams(params);
    }
}  // namespace Afire
