#include <gtest/gtest.h>

#include "afire/animation/Skeleton.hpp"
#include "afire/config.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Constants.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/MeshSubmesh.hpp"
#include "afire/scene/mesh/SkinnedMesh.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"
#include "afire/scene/submit/SceneDrawListSorter.hpp"
#include "afire/scene/submit/SceneSkinnedDrawPalette.hpp"
#include "afire/scene/submit/SkinnedSceneDrawMaterialApplicator.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

class NoOpEngineContext final : public Afire::IEngineContext {
public:
    Afire::Window& GetWindow() override { std::terminate(); }
    Afire::IFramePresenter& GetFramePresenter() override { std::terminate(); }
    Afire::IInput& GetInput() override { std::terminate(); }
    void GetFramebufferSize(int& outWidth, int& outHeight) const override {
        outWidth = 1280;
        outHeight = 720;
    }
    void SetSceneRenderParams(const Afire::SceneRenderParams& /*params*/) override {}
    Afire::SoundEngine* TryGetSoundEngine() noexcept override { return nullptr; }
    Afire::Scene* TryGetScene() noexcept override { return nullptr; }
    Afire::IImGuiLayer* TryGetImGuiLayer() noexcept override { return nullptr; }
};

[[nodiscard]] Afire::Matrix4 MakeDemoViewProjection() {
    const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(0.785398163F, 16.0F / 9.0F, 0.08F, 120.0F);
    const Afire::Vector3 eye{0.0F, 1.55F, 4.2F};
    const Afire::Vector3 target{0.0F, 0.95F, 0.0F};
    return proj * Afire::Matrix4::LookAt(eye, target, Afire::Vector3::UnitY);
}

[[nodiscard]] bool MatricesNear(const Afire::Matrix4& a, const Afire::Matrix4& b, const float eps) {
    for (int i = 0; i < 16; ++i) {
        if (std::fabs(a.m[i] - b.m[i]) > eps) {
            return false;
        }
    }
    return true;
}

/** Demo #31 with Fox reference (animated walk); optional BrainStem animator (demo default: none). */
void SetupDemoWithFoxWorld(
        Afire::GameWorld& world,
        const char* brainStemPath,
        Afire::SharedPtr<Afire::SkinnedMesh>& outBrainStemMesh,
        Afire::SharedPtr<Afire::Skeleton>& outBrainStemSkeleton,
        const bool addBrainStemAnimatorPaused) {
    const Afire::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(brainStemPath);
    outBrainStemMesh = brain.mesh;
    outBrainStemSkeleton = brain.skeleton;

    Afire::GameObject* ground = world.CreateGameObject();
    ground->AddComponent<Afire::MeshComponent>(
            Afire::SharedPtr<Afire::Mesh>{}, Afire::SceneMeshSlot::GroundPlane, Afire::Vector3{0.46F, 0.48F, 0.50F});

    Afire::GameObject* brainStem = world.CreateGameObject();
    Afire::TransformComponent* brainTr = brainStem->AddComponent<Afire::TransformComponent>();
    brainTr->SetUniformScale(2.1F);
    brainTr->SetTranslation({0.0F, 0.03F, 0.0F});
    brainTr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, Afire::Pi * 0.15F));
    if (addBrainStemAnimatorPaused && brain.skeleton) {
        brainStem->AddComponent<Afire::AnimatorComponent>(brain.skeleton, 0U, 0.0F);
    }
    Afire::GltfAssetBinder::BindSkinnedMesh(*brainStem, brain, Afire::Vector3::One, brainStemPath);

    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        return;
    }
    const Afire::SkinnedGltfAsset fox = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    if (!fox.mesh || !fox.skeleton) {
        return;
    }
    Afire::GameObject* foxObj = world.CreateGameObject();
    Afire::TransformComponent* tr = foxObj->AddComponent<Afire::TransformComponent>();
    tr->SetUniformScale(0.032F);
    tr->SetTranslation({2.35F, 0.0F, 1.35F});
    foxObj->AddComponent<Afire::AnimatorComponent>(fox.skeleton, fox.walkClipIndex, 1.15F);
    Afire::GltfAssetBinder::BindSkinnedMesh(*foxObj, fox, Afire::Vector3::One, foxPath.CStr());
}

void SetupDemoLikeWorld(
        Afire::GameWorld& world,
        const char* brainStemPath,
        Afire::SharedPtr<Afire::SkinnedMesh>& outBrainStemMesh,
        Afire::SharedPtr<Afire::Skeleton>& outBrainStemSkeleton) {
    SetupDemoWithFoxWorld(world, brainStemPath, outBrainStemMesh, outBrainStemSkeleton, true);
}

}  // namespace

TEST(BrainStemLitSubmitEndToEndTest, ResolveForDrawPrefersSharedOverStaleSubmitRegistry) {
    Afire::SceneRenderParams params{};
    Afire::Array<Afire::SceneDrawItem> draws{};
    Afire::SceneDrawItem item{};
    item.skinnedMesh = Afire::MakeShared<Afire::SkinnedMesh>(Afire::Utf8String("regression"));
    item.jointPalette.Resize(1U);
    item.jointPalette[0] = Afire::Matrix4::Identity;
    item.jointPalette[0].m[0] = 1.0F;
    Afire::SceneSkinnedDrawPalette::AssignSubmitHandle(params, item);
    ASSERT_EQ(params.skinnedSubmitPalettes.GetSize(), 1U);

    item.jointPalette[0].m[0] = 9.0F;
    item.jointPaletteShared = Afire::MakeShared<Afire::Array<Afire::Matrix4>>();
    *item.jointPaletteShared = item.jointPalette;
  draws.PushBack(item);

    const Afire::Array<Afire::Matrix4>* resolved =
            Afire::SceneSkinnedDrawPalette::ResolveForDraw(item, &params, draws);
    ASSERT_NE(resolved, nullptr);
    EXPECT_NEAR(resolved->GetData()[0].m[0], 9.0F, 1.0e-5F);
}

TEST(BrainStemLitSubmitEndToEndTest, FillLitProducesCoherentSkinnedDrawPalettes) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    Afire::SharedPtr<Afire::SkinnedMesh> brainMesh;
    Afire::SharedPtr<Afire::Skeleton> brainSkeleton;
    SetupDemoLikeWorld(world, path.CStr(), brainMesh, brainSkeleton);
    ASSERT_TRUE(static_cast<bool>(brainMesh));
    ASSERT_TRUE(static_cast<bool>(brainSkeleton));
    ASSERT_EQ(brainMesh->GetSubmeshes().GetSize(), 59U);

    NoOpEngineContext context{};
    Afire::SceneRenderParams params{};
    Afire::LitSceneSubmitOptions options{};
    options.WithDirectionalLight({0.32F, 0.90F, 0.28F}, {1.0F, 0.97F, 0.92F}, 1.05F).WithAmbient({0.12F, 0.13F, 0.15F});

    const Afire::Matrix4 viewProj = MakeDemoViewProjection();
    const Afire::Vector3 camera{0.0F, 1.55F, 4.2F};
    world.Rendering().FillLit(context, viewProj, camera, options, params);

    Afire::Matrix4 bindPalette[Afire::Skeleton::MaxJoints]{};
    brainSkeleton->BuildBindPosePalette(bindPalette, Afire::Skeleton::MaxJoints);

    std::size_t brainStemDraws = 0;
    std::size_t skinnedDrawsWithPalette = 0;
    std::size_t fullIndexCoverage = 0;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() != brainMesh.Get()) {
            continue;
        }
        ++brainStemDraws;
        ASSERT_FALSE(draw.jointPalette.IsEmpty());
        ASSERT_EQ(draw.jointPalette.GetSize(), brainSkeleton->GetJointCount());
        EXPECT_TRUE(MatricesNear(draw.jointPalette[0], bindPalette[0], 1.0e-3F));

        if (draw.jointPalette.GetSize() == brainSkeleton->GetJointCount()) {
            bool allNear = true;
            for (std::size_t ji = 0; ji < draw.jointPalette.GetSize(); ++ji) {
                if (!MatricesNear(draw.jointPalette[ji], bindPalette[ji], 1.0e-3F)) {
                    allNear = false;
                    break;
                }
            }
            if (allNear) {
                ++skinnedDrawsWithPalette;
            }
        }

        if (draw.submeshIndex < brainMesh->GetSubmeshes().GetSize()) {
            fullIndexCoverage += brainMesh->GetSubmeshes()[draw.submeshIndex].indexCount;
        }
    }

    EXPECT_EQ(brainStemDraws, 59U);
    EXPECT_EQ(skinnedDrawsWithPalette, 59U);
    EXPECT_EQ(fullIndexCoverage, brainMesh->GetIndices().GetSize());
}

TEST(BrainStemLitSubmitEndToEndTest, VertexWeightsAreNormalized) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(brain.mesh));

    std::size_t badWeights = 0;
    for (std::size_t vi = 0; vi < brain.mesh->GetVertices().GetSize(); ++vi) {
        const Afire::SkinnedMesh::Vertex& v = brain.mesh->GetVertices()[vi];
        float sum = 0.0F;
        for (std::size_t wi = 0; wi < 4; ++wi) {
            sum += v.weights[wi];
        }
        if (std::fabs(sum - 1.0F) > 0.05F) {
            ++badWeights;
        }
    }
    EXPECT_EQ(badWeights, 0U);
}

TEST(BrainStemLitSubmitEndToEndTest, AnimatedDrawsShareIdenticalPalette) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    Afire::SharedPtr<Afire::SkinnedMesh> brainMesh;
    Afire::SharedPtr<Afire::Skeleton> brainSkeleton;
    SetupDemoLikeWorld(world, path.CStr(), brainMesh, brainSkeleton);

    Afire::GameObject* brainOwner = nullptr;
    world.Entities().ForEachActive([&](Afire::GameObject* object) {
        if (object == nullptr || brainOwner != nullptr) {
            return;
        }
        if (object->GetComponent<Afire::SkinnedMeshComponent>() != nullptr &&
            object->GetComponent<Afire::SkinnedMeshComponent>()->GetMesh().Get() == brainMesh.Get()) {
            brainOwner = object;
        }
    });
    ASSERT_NE(brainOwner, nullptr);
    Afire::AnimatorComponent* anim = brainOwner->GetComponent<Afire::AnimatorComponent>();
    ASSERT_NE(anim, nullptr);
    anim->SetSpeed(1.0F);

    NoOpEngineContext context{};
    Afire::SceneRenderParams params{};
    Afire::LitSceneSubmitOptions options{};
    const Afire::Matrix4 viewProj = MakeDemoViewProjection();
  world.Rendering().FillLit(context, viewProj, Afire::Vector3{0.0F, 1.55F, 4.2F}, options, params);

    std::size_t brainDraws = 0;
    bool haveReference = false;
    Afire::Array<Afire::Matrix4> reference;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() != brainMesh.Get()) {
            continue;
        }
        ++brainDraws;
        ASSERT_FALSE(draw.jointPalette.IsEmpty());
        if (!haveReference) {
            reference = draw.jointPalette;
            haveReference = true;
            continue;
        }
        ASSERT_EQ(draw.jointPalette.GetSize(), reference.GetSize());
        for (std::size_t ji = 0; ji < reference.GetSize(); ++ji) {
            EXPECT_TRUE(MatricesNear(draw.jointPalette[ji], reference[ji], 1.0e-4F));
        }
    }
    EXPECT_EQ(brainDraws, 59U);
    EXPECT_TRUE(haveReference);
}

TEST(BrainStemLitSubmitEndToEndTest, WithFoxAndNoBrainStemAnimatorAllSubmeshPalettesMatch) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    Afire::SharedPtr<Afire::SkinnedMesh> brainMesh;
    Afire::SharedPtr<Afire::Skeleton> brainSkeleton;
    SetupDemoWithFoxWorld(world, path.CStr(), brainMesh, brainSkeleton, false);

    NoOpEngineContext context{};
    Afire::SceneRenderParams params{};
    Afire::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(
            context,
            MakeDemoViewProjection(),
            Afire::Vector3{0.0F, 1.55F, 4.2F},
            options,
            params);

    Afire::Matrix4 bindPalette[Afire::Skeleton::MaxJoints]{};
    brainSkeleton->BuildBindPosePalette(bindPalette, Afire::Skeleton::MaxJoints);

    std::size_t brainStemDraws = 0;
    std::size_t foxDraws = 0;
    Afire::Array<Afire::Matrix4> brainReference;
    bool haveBrainReference = false;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() == brainMesh.Get()) {
            ++brainStemDraws;
            ASSERT_FALSE(draw.jointPalette.IsEmpty());
            ASSERT_TRUE(static_cast<bool>(draw.jointPaletteShared));
            ASSERT_FALSE(draw.jointPaletteShared->IsEmpty());
            ASSERT_NE(draw.skinnedPaletteHandle, Afire::SceneRenderParams::kInvalidSkinnedPaletteHandle);
            ASSERT_LT(draw.skinnedPaletteHandle, params.skinnedSubmitPalettes.GetSize());
            ASSERT_EQ(
                    draw.jointPaletteShared.Get(),
                    params.skinnedSubmitPalettes[draw.skinnedPaletteHandle].Get());
            if (!haveBrainReference) {
                brainReference = draw.jointPalette;
                haveBrainReference = true;
            } else {
                ASSERT_EQ(draw.jointPalette.GetSize(), brainReference.GetSize());
                for (std::size_t ji = 0; ji < brainReference.GetSize(); ++ji) {
                    EXPECT_TRUE(MatricesNear(draw.jointPalette[ji], brainReference[ji], 1.0e-4F));
                }
            }
            EXPECT_TRUE(MatricesNear(draw.jointPalette[0], bindPalette[0], 1.0e-3F));
            continue;
        }
        if (draw.skinnedMesh) {
            ++foxDraws;
            ASSERT_FALSE(draw.jointPalette.IsEmpty());
            EXPECT_NE(draw.jointPalette.GetSize(), brainReference.GetSize());
        }
    }
    EXPECT_EQ(brainStemDraws, 59U);
    EXPECT_GE(foxDraws, 1U);
    EXPECT_TRUE(haveBrainReference);

    const std::size_t expectedJoints = brainSkeleton->GetJointCount();
    std::uint32_t brainStemHandle = Afire::SceneRenderParams::kInvalidSkinnedPaletteHandle;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() != brainMesh.Get()) {
            continue;
        }
        EXPECT_NE(draw.submeshIndex, Afire::kSceneDrawFullSubmesh);
        EXPECT_LT(draw.submeshIndex, brainMesh->GetSubmeshes().GetSize());
        const Afire::Array<Afire::Matrix4>* gpuPalette =
                Afire::SceneSkinnedDrawPalette::ResolveForDraw(draw, &params, params.draws);
        ASSERT_NE(gpuPalette, nullptr);
        EXPECT_EQ(gpuPalette->GetSize(), expectedJoints);
        if (brainStemHandle == Afire::SceneRenderParams::kInvalidSkinnedPaletteHandle) {
            brainStemHandle = draw.skinnedPaletteHandle;
        } else {
            EXPECT_EQ(draw.skinnedPaletteHandle, brainStemHandle);
        }
    }
}

TEST(BrainStemLitSubmitEndToEndTest, DemoExactNoAnimatorAppendSortPartitionPalettes) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(brain.mesh));
    ASSERT_TRUE(static_cast<bool>(brain.skeleton));

    Afire::GameObject* brainStem = world.CreateGameObject();
    Afire::TransformComponent* brainTr = brainStem->AddComponent<Afire::TransformComponent>();
    brainTr->SetUniformScale(2.1F);
    brainTr->SetTranslation({0.0F, 0.03F, 0.0F});
    brainTr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, Afire::Pi * 0.15F));
    Afire::GltfAssetBinder::BindSkinnedMesh(*brainStem, brain, Afire::Vector3::One, path.CStr());

    NoOpEngineContext context{};
    Afire::SceneRenderParams params{};
    Afire::LitSceneSubmitOptions options{};
    const Afire::Matrix4 viewProj = MakeDemoViewProjection();
    world.Rendering().FillLit(context, viewProj, Afire::Vector3{0.0F, 1.55F, 4.2F}, options, params);

    Afire::Matrix4 bindPalette[Afire::Skeleton::MaxJoints]{};
    brain.skeleton->BuildBindPosePalette(bindPalette, Afire::Skeleton::MaxJoints);

    std::size_t brainStemDraws = 0;
    Afire::Array<Afire::Matrix4> reference;
    bool haveReference = false;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() != brain.mesh.Get()) {
            continue;
        }
        ++brainStemDraws;
        ASSERT_FALSE(draw.jointPalette.IsEmpty());
        EXPECT_EQ(draw.jointPalette.GetSize(), brain.skeleton->GetJointCount());
        EXPECT_TRUE(MatricesNear(draw.jointPalette[0], bindPalette[0], 1.0e-3F));
        if (!haveReference) {
            reference = draw.jointPalette;
            haveReference = true;
            continue;
        }
        ASSERT_EQ(draw.jointPalette.GetSize(), reference.GetSize());
        for (std::size_t ji = 0; ji < reference.GetSize(); ++ji) {
            EXPECT_TRUE(MatricesNear(draw.jointPalette[ji], reference[ji], 1.0e-4F));
        }
    }
    EXPECT_EQ(brainStemDraws, 59U);
    EXPECT_TRUE(haveReference);
}

TEST(BrainStemLitSubmitEndToEndTest, WithFoxDualAnimatedSubmitsCorrectBrainStemJointPalette) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    Afire::SharedPtr<Afire::SkinnedMesh> brainMesh;
    Afire::SharedPtr<Afire::Skeleton> brainSkeleton;
    SetupDemoWithFoxWorld(world, path.CStr(), brainMesh, brainSkeleton, true);

    Afire::GameObject* brainOwner = nullptr;
    world.Entities().ForEachActive([&](Afire::GameObject* object) {
        if (brainOwner != nullptr || object == nullptr) {
            return;
        }
        if (object->GetComponent<Afire::SkinnedMeshComponent>() != nullptr &&
            object->GetComponent<Afire::SkinnedMeshComponent>()->GetMesh().Get() == brainMesh.Get()) {
            brainOwner = object;
        }
    });
    ASSERT_NE(brainOwner, nullptr);
    if (Afire::AnimatorComponent* anim = brainOwner->GetComponent<Afire::AnimatorComponent>()) {
        anim->SetSpeed(1.0F);
    }

    NoOpEngineContext context{};
    const Afire::Matrix4 viewProj = MakeDemoViewProjection();
    for (int frame = 0; frame < 6; ++frame) {
        const float t = static_cast<float>(frame) * (1.0F / 60.0F);
        world.GetSkinnedAnimationService().BeginSubmitFrame(static_cast<std::uint32_t>(frame + 1U));
        Afire::SceneRenderParams params{};
        Afire::LitSceneSubmitOptions options{};
        world.Rendering().FillLit(
                context,
                viewProj,
                Afire::Vector3{0.0F, 1.55F, 4.2F},
                options,
                params);

        const std::size_t expectedJoints = brainSkeleton->GetJointCount();
        for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
            const Afire::SceneDrawItem& draw = params.draws[di];
            if (draw.skinnedMesh.Get() != brainMesh.Get()) {
                continue;
            }
            ASSERT_FALSE(draw.jointPalette.IsEmpty());
            EXPECT_EQ(draw.jointPalette.GetSize(), expectedJoints);
            const Afire::Array<Afire::Matrix4>* gpuPalette =
                    Afire::SceneSkinnedDrawPalette::ResolveForDraw(draw, &params, params.draws);
            ASSERT_NE(gpuPalette, nullptr);
            EXPECT_EQ(gpuPalette->GetSize(), expectedJoints);
        }
        (void)t;
    }
}

TEST(BrainStemLitSubmitEndToEndTest, WithFoxDemoBVHCullingAllBrainStemSubmeshesGpuResolvable) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    Afire::SharedPtr<Afire::SkinnedMesh> brainMesh;
    Afire::SharedPtr<Afire::Skeleton> brainSkeleton;
    SetupDemoWithFoxWorld(world, path.CStr(), brainMesh, brainSkeleton, false);

    Afire::Scene scene{};
    scene.SetSpatialPartitionKind(Afire::ScenePartitionKind::BoundingVolumeHierarchy);
    scene.ApplySpatialPolicyFromFirstMatchingObject();

    NoOpEngineContext context{};
    Afire::SceneRenderParams params{};
    Afire::LitSceneSubmitOptions options{};
    options.WithSceneForCulling(&scene);
    world.Rendering().FillLit(
            context,
            MakeDemoViewProjection(),
            Afire::Vector3{0.0F, 1.55F, 4.2F},
            options,
            params);

    Afire::Matrix4 bindPalette[Afire::Skeleton::MaxJoints]{};
    brainSkeleton->BuildBindPosePalette(bindPalette, Afire::Skeleton::MaxJoints);

    std::size_t brainStemResolved = 0;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() != brainMesh.Get()) {
            continue;
        }
        const Afire::Array<Afire::Matrix4>* gpuPalette =
                Afire::SceneSkinnedDrawPalette::ResolveForDraw(draw, &params, params.draws);
        ASSERT_NE(gpuPalette, nullptr);
        ASSERT_FALSE(gpuPalette->IsEmpty());
        EXPECT_TRUE(MatricesNear((*gpuPalette)[0], bindPalette[0], 1.0e-3F));
        ++brainStemResolved;
    }
    EXPECT_EQ(brainStemResolved, 59U);
}

TEST(BrainStemLitSubmitEndToEndTest, AppendSkinnedDrawsReplicatesPaletteAcrossSubmeshes) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(brain.mesh));

    Afire::GameObject* brainStem = world.CreateGameObject();
    Afire::GltfAssetBinder::BindSkinnedMesh(*brainStem, brain, Afire::Vector3::One, path.CStr());
    const Afire::MultiMaterialComponent* multi = brainStem->GetComponent<Afire::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);

    Afire::SceneRenderParams params{};
    const auto findTex = [&](const Afire::SharedPtr<Afire::Texture2D>& /*tex*/,
                             Afire::Vector2* /*uvScale*/,
                             Afire::Vector2* /*uvOffset*/) -> std::int32_t { return -1; };
    Afire::SkinnedSceneDrawMaterialApplicator applicator(params, findTex);

    Afire::SceneDrawItem base{};
    base.mesh = Afire::SceneMeshSlot::Custom;
    base.skinnedMesh = brain.mesh;
    base.albedo = Afire::Vector3::One;
    base.jointPalette.Resize(brain.skeleton->GetJointCount());
    for (std::size_t ji = 0; ji < base.jointPalette.GetSize(); ++ji) {
        base.jointPalette[ji] = Afire::Matrix4::Identity;
        base.jointPalette[ji].m[0] = 3.14159F + static_cast<float>(ji) * 0.001F;
    }

    Afire::Array<Afire::SceneDrawItem> drawList;
    drawList.Reserve(8);
    applicator.AppendSkinnedDraws(drawList, base, *brain.mesh, nullptr, multi);
    ASSERT_EQ(drawList.GetSize(), brain.mesh->GetSubmeshes().GetSize());

    Afire::SceneDrawListSorter::StableSortOpaqueDraws(drawList);
    Afire::SceneRenderParams partitioned{};
    Afire::SceneDrawListSorter::PartitionIntoSceneParams(
            drawList, partitioned, Afire::Vector3{0.0F, 1.55F, 4.2F});

    for (std::size_t di = 0; di < partitioned.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = partitioned.draws[di];
        ASSERT_FALSE(draw.jointPalette.IsEmpty());
        EXPECT_EQ(draw.jointPalette.GetSize(), base.jointPalette.GetSize());
        for (std::size_t ji = 0; ji < base.jointPalette.GetSize(); ++ji) {
            EXPECT_TRUE(MatricesNear(draw.jointPalette[ji], base.jointPalette[ji], 1.0e-5F));
        }
    }
}

namespace {

[[nodiscard]] std::uint32_t MaxInfluenceJointIndex(const Afire::SkinnedMesh& mesh) {
    std::uint32_t maxJoint = 0;
    const auto& verts = mesh.GetVertices();
    for (std::size_t vi = 0; vi < verts.GetSize(); ++vi) {
        for (std::size_t wi = 0; wi < 4; ++wi) {
            if (verts[vi].weights[wi] <= 1.0e-6F) {
                continue;
            }
            maxJoint = std::max(maxJoint, verts[vi].joints[wi]);
        }
    }
    return maxJoint;
}

}  // namespace

TEST(BrainStemLitSubmitEndToEndTest, WithFoxAnimatedPalettesNeverUndersizedForMesh) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    Afire::SharedPtr<Afire::SkinnedMesh> brainMesh;
    Afire::SharedPtr<Afire::Skeleton> brainSkeleton;
    SetupDemoWithFoxWorld(world, path.CStr(), brainMesh, brainSkeleton, true);

    Afire::GameObject* brainOwner = nullptr;
    world.Entities().ForEachActive([&](Afire::GameObject* object) {
        if (brainOwner != nullptr || object == nullptr) {
            return;
        }
        if (object->GetComponent<Afire::SkinnedMeshComponent>() != nullptr &&
            object->GetComponent<Afire::SkinnedMeshComponent>()->GetMesh().Get() == brainMesh.Get()) {
            brainOwner = object;
        }
    });
    ASSERT_NE(brainOwner, nullptr);
    if (Afire::AnimatorComponent* anim = brainOwner->GetComponent<Afire::AnimatorComponent>()) {
        anim->SetSpeed(1.0F);
    }

    const std::uint32_t brainRequired = MaxInfluenceJointIndex(*brainMesh) + 1U;
    EXPECT_EQ(brainSkeleton->GetJointCount(), brainRequired);

    NoOpEngineContext context{};
    Afire::SceneRenderParams params{};
    Afire::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(
            context,
            MakeDemoViewProjection(),
            Afire::Vector3{0.0F, 1.55F, 4.2F},
            options,
            params);

    Afire::SharedPtr<Afire::SkinnedMesh> foxMesh;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh && draw.skinnedMesh.Get() != brainMesh.Get()) {
            foxMesh = draw.skinnedMesh;
            break;
        }
    }
    ASSERT_TRUE(static_cast<bool>(foxMesh));
    const std::uint32_t foxRequired = MaxInfluenceJointIndex(*foxMesh) + 1U;
    EXPECT_NE(foxRequired, brainRequired);

    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Afire::SceneDrawItem& draw = params.draws[di];
        if (!draw.skinnedMesh) {
            continue;
        }
        const std::uint32_t required = draw.skinnedMesh.Get() == brainMesh.Get() ? brainRequired : foxRequired;
        const Afire::Array<Afire::Matrix4>* gpuPalette =
                Afire::SceneSkinnedDrawPalette::ResolveForDraw(draw, &params, params.draws);
        ASSERT_NE(gpuPalette, nullptr);
        ASSERT_FALSE(gpuPalette->IsEmpty());
        EXPECT_GE(gpuPalette->GetSize(), static_cast<std::size_t>(required));
    }
}