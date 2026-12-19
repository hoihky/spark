#include "afire/demo/SkinnedMultiMaterial3DDemo.hpp"

#include "afire/config.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"
#include "afire/engine/IInput.hpp"
#include "afire/render/scene/SceneGroundExtent.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"

#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdio>
#include <format>
#include <string>

namespace Afire {
namespace {

/** Set false to isolate BrainStem (no Fox draw / animation / second skinned mesh in the pool). */
constexpr bool kLoadFoxReference = true;

[[nodiscard]] bool TryResolveModelPath(const char* relativePath, char* outPath, const std::size_t outSize) {
    if (relativePath == nullptr || relativePath[0] == '\0' || outPath == nullptr || outSize == 0) {
        return false;
    }
    const char* roots[] = {AFIRE_ASSETS_DIR, AFIRE_BUILD_ASSETS_DIR, "assets", nullptr};
    for (std::size_t ri = 0; roots[ri] != nullptr; ++ri) {
        std::snprintf(outPath, outSize, "%s%s", roots[ri], relativePath);
        FILE* file = std::fopen(outPath, "rb");
        if (file != nullptr) {
            std::fclose(file);
            return true;
        }
    }
    return false;
}

[[nodiscard]] float UniformScaleForHeight(const SkinnedMesh& mesh, const float targetHeightM) {
    if (mesh.GetVertices().IsEmpty()) {
        return 1.0F;
    }
    Vector3 bmin = mesh.GetVertices()[0].position;
    Vector3 bmax = bmin;
    for (std::size_t vi = 1; vi < mesh.GetVertices().GetSize(); ++vi) {
        const Vector3& p = mesh.GetVertices()[vi].position;
        bmin.x = std::min(bmin.x, p.x);
        bmin.y = std::min(bmin.y, p.y);
        bmin.z = std::min(bmin.z, p.z);
        bmax.x = std::max(bmax.x, p.x);
        bmax.y = std::max(bmax.y, p.y);
        bmax.z = std::max(bmax.z, p.z);
    }
    const float height = bmax.y - bmin.y;
    if (height < 1.0e-4F) {
        return 1.0F;
    }
    return targetHeightM / height;
}

void SpawnGround(GameWorld& world, Array<GameObject*>& roots) {
    SharedPtr<Mesh> ground = MakeShared<Mesh>(Utf8String("SkinnedMultiMatGround"));
    *ground = Mesh::CreateGroundPlane(kSceneGroundHalfExtent);
    world.Assets().RegisterMesh(ground, "afire/demo/skinned_multi_mat_ground");

    GameObject* groundObject = world.Entities().Create();
    groundObject->GetName() = Utf8String("Ground");
    groundObject->AddComponent<MeshComponent>(ground, SceneMeshSlot::GroundPlane, Vector3{0.46F, 0.48F, 0.50F});
    roots.PushBack(groundObject);
}

}  // namespace

void SkinnedMultiMaterial3DDemo::CaptureBrainStemSlotBaseline() {
    brainStemSlotBaseline.Clear();
    if (brainStemObject == nullptr) {
        return;
    }
    const MultiMaterialComponent* multi = brainStemObject->GetComponent<MultiMaterialComponent>();
    if (multi == nullptr) {
        return;
    }
    brainStemSlotBaseline.Resize(multi->GetSlotCount());
    for (std::size_t si = 0; si < multi->GetSlotCount(); ++si) {
        const MultiMaterialComponent::Slot& slot = multi->GetSlot(si);
        brainStemSlotBaseline[si].tint = slot.tint;
        brainStemSlotBaseline[si].emissiveIntensity = slot.emissiveIntensity;
    }
}

void SkinnedMultiMaterial3DDemo::ApplySlotHighlight(GameWorld& world) {
    if (brainStemObject == nullptr) {
        return;
    }
    MultiMaterialComponent* multi = brainStemObject->GetComponent<MultiMaterialComponent>();
    if (multi == nullptr || multi->GetSlotCount() == 0U) {
        return;
    }
    if (brainStemSlotBaseline.GetSize() != multi->GetSlotCount()) {
        CaptureBrainStemSlotBaseline();
    }
    highlightedSlot %= multi->GetSlotCount();
    for (std::size_t si = 0; si < multi->GetSlotCount(); ++si) {
        MultiMaterialComponent::Slot& slot = multi->GetSlot(si);
        if (si < brainStemSlotBaseline.GetSize()) {
            slot.tint = brainStemSlotBaseline[si].tint;
            slot.emissiveIntensity = brainStemSlotBaseline[si].emissiveIntensity;
        }
        if (si == highlightedSlot) {
            slot.tint = {
                    slot.tint.x * 1.18F,
                    slot.tint.y * 1.08F,
                    slot.tint.z * 0.92F};
            slot.emissiveIntensity = std::max(slot.emissiveIntensity, 0.12F);
        }
    }
    (void)world;
    brainStemObject->EmitSignal(SignalId::MeshDirty, SignalPayload{}, multi);
}

void SkinnedMultiMaterial3DDemo::Load(GameWorld& world, IEngineContext& /*context*/) {
    roots.Clear();
    brainStemObject = nullptr;
    foxReferenceObject = nullptr;
    brainStemLoaded = false;
    foxLoaded = false;
    brainStemSubmeshCount = 0;
    materialSlotCount = 0;
    highlightedSlot = 0;
    brainStemSlotBaseline.Clear();

    SpawnGround(world, roots);

    char pathBuf[768]{};
    if (TryResolveModelPath("/models/BrainStem.glb", pathBuf, sizeof(pathBuf))) {
        const AssetLoadOutcome<SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(pathBuf);
        const SkinnedGltfAsset& asset = loaded.value;
        if (!loaded.ok) {
            const Utf8String err = loaded.errorMessage.IsEmpty()
                    ? world.Assets().GetLoadError(pathBuf, AssetLoadJobKind::SkinnedGltf)
                    : loaded.errorMessage;
            std::fprintf(stderr, "Afire: SkinnedMultiMaterial BrainStem load failed: %s\n", err.CStr());
        }
        if (asset.mesh && asset.skeleton) {
            brainStemSubmeshCount = asset.mesh->GetSubmeshes().GetSize();
            materialSlotCount = asset.materials.GetSize();

            brainStemObject = world.Entities().Create();
            brainStemObject->GetName() = Utf8String("BrainStemMultiMat");
            TransformComponent* tr = brainStemObject->AddComponent<TransformComponent>();
            const float uniformScale = UniformScaleForHeight(*asset.mesh, 2.1F);
            tr->SetUniformScale(uniformScale);
            tr->SetTranslation({0.0F, 0.03F, 0.0F});
            tr->SetRotation(Quaternion::FromAxisAngle(Vector3::UnitY, Pi * 0.15F));

            GltfAssetBinder::BindSkinnedMesh(*brainStemObject, asset, Vector3::One, pathBuf);

            roots.PushBack(brainStemObject);
            brainStemLoaded = true;
            CaptureBrainStemSlotBaseline();
        }
    }

    if (kLoadFoxReference && TryResolveModelPath("/models/Fox.glb", pathBuf, sizeof(pathBuf))) {
        const AssetLoadOutcome<SkinnedGltfAsset> foxOutcome = world.Assets().TryLoadSkinnedGltf(pathBuf);
        const SkinnedGltfAsset& foxAsset = foxOutcome.value;
        if (!foxOutcome.ok) {
            const Utf8String err = foxOutcome.errorMessage.IsEmpty()
                    ? world.Assets().GetLoadError(pathBuf, AssetLoadJobKind::SkinnedGltf)
                    : foxOutcome.errorMessage;
            std::fprintf(stderr, "Afire: SkinnedMultiMaterial Fox load failed: %s\n", err.CStr());
        }
        if (foxAsset.mesh && foxAsset.skeleton) {
            foxReferenceObject = world.Entities().Create();
            foxReferenceObject->GetName() = Utf8String("FoxSingleMat");
            TransformComponent* foxTr = foxReferenceObject->AddComponent<TransformComponent>();
            foxTr->SetUniformScale(0.032F);
            foxTr->SetTranslation({2.35F, 0.0F, 1.35F});
            foxTr->SetRotation(Quaternion::FromAxisAngle(Vector3::UnitY, -Pi * 0.35F));

            foxReferenceObject->AddComponent<AnimatorComponent>(foxAsset.skeleton, foxAsset.walkClipIndex, 1.15F);
            GltfAssetBinder::BindSkinnedMesh(*foxReferenceObject, foxAsset, Vector3::One, pathBuf);
            roots.PushBack(foxReferenceObject);
            foxLoaded = true;
        }
    }

    helpHud.Mount(world, "Skinned multi-material");
    helpHud.SetControlHints(
            "F1 mouse lock · WASD fly · T highlight submesh slot · A BrainStem anim · O toggle Fox · V variants");
    const std::string detail = std::format(
            "BrainStem.glb — {} submeshes, {} glTF materials (bind pose until A plays anim) ({})\n"
            "Fox.glb — {} (kLoadFoxReference={})\n"
            "\n"
            "LoadSkinnedGltf(path); GltfAssetBinder::BindSkinnedMesh(go, asset, …, path);\n"
            "Submit: one skinned draw per submesh, slot = submesh.materialIndex",
            brainStemSubmeshCount,
            materialSlotCount,
            brainStemLoaded ? "loaded" : "missing",
            foxLoaded ? "loaded (animated walk)" : (kLoadFoxReference ? "missing" : "disabled for isolation"),
            kLoadFoxReference);
    helpHud.SetDetail(detail.c_str());

    camera.position = {0.0F, 1.55F, 4.2F};
    camera.SnapLookAt({0.0F, 0.95F, 0.0F});
    camera.moveSpeed = 4.5F;
}

void SkinnedMultiMaterial3DDemo::Unload(GameWorld& world) {
    helpHud.Unmount(world);
    for (std::size_t i = 0; i < roots.GetSize(); ++i) {
        if (roots[i] != nullptr) {
            world.DestroyGameObject(roots[i]);
        }
    }
    roots.Clear();
    brainStemObject = nullptr;
    foxReferenceObject = nullptr;
    brainStemLoaded = false;
    foxLoaded = false;
}

void SkinnedMultiMaterial3DDemo::Simulate(const FrameTiming& timing, IEngineContext& context) {
    IInput& input = context.GetInput();
    if (input.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
        input.SetCursorCaptured(!input.IsCursorCaptured());
    }
    if (input.IsCursorCaptured()) {
        if (timing.frameIndex > 0) {
            camera.AddLook(input.GetMouseDeltaX(), input.GetMouseDeltaY());
        }
        camera.ProcessMovement(input, timing.deltaTimeSeconds);
    }

    if (input.IsKeyPressedThisFrame(GLFW_KEY_T) && brainStemObject != nullptr) {
        MultiMaterialComponent* multi = brainStemObject->GetComponent<MultiMaterialComponent>();
        if (multi != nullptr && multi->GetSlotCount() > 0U) {
            highlightedSlot = (highlightedSlot + 1U) % multi->GetSlotCount();
            ApplySlotHighlight(brainStemObject->GetWorld());
        }
    }
    if (input.IsKeyPressedThisFrame(GLFW_KEY_V) && brainStemObject != nullptr) {
        if (MultiMaterialComponent* multi = brainStemObject->GetComponent<MultiMaterialComponent>()) {
            multi->CycleActiveVariant();
        }
    }
    if (input.IsKeyPressedThisFrame(GLFW_KEY_O) && foxReferenceObject != nullptr) {
        foxReferenceObject->SetActive(!foxReferenceObject->IsActiveSelf());
    }
    if (input.IsKeyPressedThisFrame(GLFW_KEY_A) && brainStemObject != nullptr) {
        AnimatorComponent* anim = brainStemObject->GetComponent<AnimatorComponent>();
        const SkinnedMeshComponent* smc = brainStemObject->GetComponent<SkinnedMeshComponent>();
        if (anim == nullptr) {
            if (smc != nullptr && smc->GetSkeleton()) {
                brainStemObject->AddComponent<AnimatorComponent>(smc->GetSkeleton(), 0U, 1.0F);
            }
        } else if (anim->GetSpeed() < 1.0e-4F) {
            anim->SetSpeed(1.0F);
        } else {
            anim->SetSpeed(0.0F);
        }
    }

    helpHud.Update(timing, context);
}

void SkinnedMultiMaterial3DDemo::Render(Scene& scene, GameWorld& world, IEngineContext& context) {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;

    const Matrix4 proj = Matrix4::PerspectiveVulkan(DegreesToRadians(45.0F), aspect, 0.08F, 120.0F);
    const Matrix4 view = camera.ViewMatrix();
    const Matrix4 viewProj = proj * view;

    scene.SetSpatialPartitionKind(ScenePartitionKind::BoundingVolumeHierarchy);
    scene.ApplySpatialPolicyFromFirstMatchingObject();

    SceneRenderParams params{};
    params.iblEnabled = false;
    params.directionalShadowsEnabled = true;
    params.ssaoEnabled = false;

    LitSceneSubmitOptions litOptions{};
    litOptions.WithDirectionalLight(
                     Vector3{0.32F, 0.90F, 0.28F}.Normalized(),
                     Vector3{1.0F, 0.97F, 0.92F},
                     1.05F)
            .WithAmbient(Vector3{0.12F, 0.13F, 0.15F})
            .WithSceneForCulling(&scene);
    world.Rendering().FillLit(context, viewProj, camera.position, litOptions, params);

    scene.ForEachTextOverlay([&params](const TextOverlayComponent& text) {
        ScreenTextDraw draw{};
        draw.text = text.GetText();
        draw.x = text.GetScreenX();
        draw.y = text.GetScreenY();
        draw.sizePixels = text.GetFontSizePixels();
        draw.color = text.GetColor();
        draw.alpha = text.GetAlpha();
        draw.paintOrder = params.NextUiPaintOrder();
        params.screenTexts.PushBack(MoveTemp(draw));
    });

    helpHud.PatchSceneRenderParams(params, world);
    context.SetSceneRenderParams(params);
}

}  // namespace Afire