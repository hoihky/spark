#include <gtest/gtest.h>

#include "spark/animation/Skeleton.hpp"
#include "spark/config.hpp"
#include "spark/ecs/components/animation/AnimatorComponent.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "spark/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/engine/IEngineContext.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/math/Constants.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/math/Quaternion.hpp"
#include "spark/scene/assets/gltf/GltfAssetBindings.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/mesh/MeshSubmesh.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"
#include "spark/scene/texture/Texture2D.hpp"
#include "spark/scene/core/Scene.hpp"
#include "spark/scene/submit/LitSceneSubmitOptions.hpp"
#include "spark/scene/submit/SceneDrawListSorter.hpp"
#include "spark/scene/submit/SceneSkinnedDrawPalette.hpp"
#include "spark/scene/submit/SkinnedSceneDrawMaterialApplicator.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

class NoOpEngineContext final : public Spark::IEngineContext {
public:
    Spark::Window& GetWindow() override { std::terminate(); }
    Spark::IFramePresenter& GetFramePresenter() override { std::terminate(); }
    Spark::IInput& GetInput() override { std::terminate(); }
    void GetFramebufferSize(int& outWidth, int& outHeight) const override {
        outWidth = 1280;
        outHeight = 720;
    }
    void SetSceneRenderParams(const Spark::SceneRenderParams& /*params*/) override {}
    Spark::SoundEngine* TryGetSoundEngine() noexcept override { return nullptr; }
    Spark::Scene* TryGetScene() noexcept override { return nullptr; }
    Spark::IImGuiLayer* TryGetImGuiLayer() noexcept override { return nullptr; }
};

[[nodiscard]] Spark::Matrix4 MakeDemoViewProjection() {
    const Spark::Matrix4 proj = Spark::Matrix4::PerspectiveVulkan(0.785398163F, 16.0F / 9.0F, 0.08F, 120.0F);
    const Spark::Vector3 eye{0.0F, 1.55F, 4.2F};
    const Spark::Vector3 target{0.0F, 0.95F, 0.0F};
    return proj * Spark::Matrix4::LookAt(eye, target, Spark::Vector3::UnitY);
}

[[nodiscard]] bool MatricesNear(const Spark::Matrix4& a, const Spark::Matrix4& b, const float eps) {
    for (int i = 0; i < 16; ++i) {
        if (std::fabs(a.m[i] - b.m[i]) > eps) {
            return false;
        }
    }
    return true;
}

/** Demo #31 with Fox reference (animated walk); optional BrainStem animator (demo default: none). */
void SetupDemoWithFoxWorld(
        Spark::GameWorld& world,
        const char* brainStemPath,
        Spark::SharedPtr<Spark::SkinnedMesh>& outBrainStemMesh,
        Spark::SharedPtr<Spark::Skeleton>& outBrainStemSkeleton,
        const bool addBrainStemAnimatorPaused) {
    const Spark::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(brainStemPath);
    outBrainStemMesh = brain.mesh;
    outBrainStemSkeleton = brain.skeleton;

    Spark::GameObject* ground = world.CreateGameObject();
    ground->AddComponent<Spark::MeshComponent>(
            Spark::SharedPtr<Spark::Mesh>{}, Spark::SceneMeshSlot::GroundPlane, Spark::Vector3{0.46F, 0.48F, 0.50F});

    Spark::GameObject* brainStem = world.CreateGameObject();
    Spark::TransformComponent* brainTr = brainStem->AddComponent<Spark::TransformComponent>();
    brainTr->SetUniformScale(2.1F);
    brainTr->SetTranslation({0.0F, 0.03F, 0.0F});
    brainTr->SetRotation(Spark::Quaternion::FromAxisAngle(Spark::Vector3::UnitY, Spark::Pi * 0.15F));
    if (addBrainStemAnimatorPaused && brain.skeleton) {
        brainStem->AddComponent<Spark::AnimatorComponent>(brain.skeleton, 0U, 0.0F);
    }
    Spark::GltfAssetBinder::BindSkinnedMesh(*brainStem, brain, Spark::Vector3::One, brainStemPath);

    Spark::Utf8String foxPath(SPARK_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        return;
    }
    const Spark::SkinnedGltfAsset fox = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    if (!fox.mesh || !fox.skeleton) {
        return;
    }
    Spark::GameObject* foxObj = world.CreateGameObject();
    Spark::TransformComponent* tr = foxObj->AddComponent<Spark::TransformComponent>();
    tr->SetUniformScale(0.032F);
    tr->SetTranslation({2.35F, 0.0F, 1.35F});
    foxObj->AddComponent<Spark::AnimatorComponent>(fox.skeleton, fox.walkClipIndex, 1.15F);
    Spark::GltfAssetBinder::BindSkinnedMesh(*foxObj, fox, Spark::Vector3::One, foxPath.CStr());
}

void SetupDemoLikeWorld(
        Spark::GameWorld& world,
        const char* brainStemPath,
        Spark::SharedPtr<Spark::SkinnedMesh>& outBrainStemMesh,
        Spark::SharedPtr<Spark::Skeleton>& outBrainStemSkeleton) {
    SetupDemoWithFoxWorld(world, brainStemPath, outBrainStemMesh, outBrainStemSkeleton, true);
}

}  // namespace

TEST(BrainStemLitSubmitEndToEndTest, ResolveForDrawPrefersSharedOverStaleSubmitRegistry) {
    Spark::SceneRenderParams params{};
    Spark::Array<Spark::SceneDrawItem> draws{};
    Spark::SceneDrawItem item{};
    item.skinnedMesh = Spark::MakeShared<Spark::SkinnedMesh>(Spark::Utf8String("regression"));
    item.jointPalette.Resize(1U);
    item.jointPalette[0] = Spark::Matrix4::Identity;
    item.jointPalette[0].m[0] = 1.0F;
    Spark::SceneSkinnedDrawPalette::AssignSubmitHandle(params, item);
    ASSERT_EQ(params.skinnedSubmitPalettes.GetSize(), 1U);

    item.jointPalette[0].m[0] = 9.0F;
    item.jointPaletteShared = Spark::MakeShared<Spark::Array<Spark::Matrix4>>();
    *item.jointPaletteShared = item.jointPalette;
  draws.PushBack(item);

    const Spark::Array<Spark::Matrix4>* resolved =
            Spark::SceneSkinnedDrawPalette::ResolveForDraw(item, &params, draws);
    ASSERT_NE(resolved, nullptr);
    EXPECT_NEAR(resolved->GetData()[0].m[0], 9.0F, 1.0e-5F);
}

TEST(BrainStemLitSubmitEndToEndTest, FillLitProducesCoherentSkinnedDrawPalettes) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    Spark::SharedPtr<Spark::SkinnedMesh> brainMesh;
    Spark::SharedPtr<Spark::Skeleton> brainSkeleton;
    SetupDemoLikeWorld(world, path.CStr(), brainMesh, brainSkeleton);
    ASSERT_TRUE(static_cast<bool>(brainMesh));
    ASSERT_TRUE(static_cast<bool>(brainSkeleton));
    ASSERT_EQ(brainMesh->GetSubmeshes().GetSize(), 59U);

    NoOpEngineContext context{};
    Spark::SceneRenderParams params{};
    Spark::LitSceneSubmitOptions options{};
    options.WithDirectionalLight({0.32F, 0.90F, 0.28F}, {1.0F, 0.97F, 0.92F}, 1.05F).WithAmbient({0.12F, 0.13F, 0.15F});

    const Spark::Matrix4 viewProj = MakeDemoViewProjection();
    const Spark::Vector3 camera{0.0F, 1.55F, 4.2F};
    world.Rendering().FillLit(context, viewProj, camera, options, params);

    Spark::Matrix4 bindPalette[Spark::Skeleton::MaxJoints]{};
    brainSkeleton->BuildBindPosePalette(bindPalette, Spark::Skeleton::MaxJoints);

    std::size_t brainStemDraws = 0;
    std::size_t skinnedDrawsWithPalette = 0;
    std::size_t fullIndexCoverage = 0;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = params.draws[di];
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
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(brain.mesh));

    std::size_t badWeights = 0;
    for (std::size_t vi = 0; vi < brain.mesh->GetVertices().GetSize(); ++vi) {
        const Spark::SkinnedMesh::Vertex& v = brain.mesh->GetVertices()[vi];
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
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    Spark::SharedPtr<Spark::SkinnedMesh> brainMesh;
    Spark::SharedPtr<Spark::Skeleton> brainSkeleton;
    SetupDemoLikeWorld(world, path.CStr(), brainMesh, brainSkeleton);

    Spark::GameObject* brainOwner = nullptr;
    world.Entities().ForEachActive([&](Spark::GameObject* object) {
        if (object == nullptr || brainOwner != nullptr) {
            return;
        }
        if (object->GetComponent<Spark::SkinnedMeshComponent>() != nullptr &&
            object->GetComponent<Spark::SkinnedMeshComponent>()->GetMesh().Get() == brainMesh.Get()) {
            brainOwner = object;
        }
    });
    ASSERT_NE(brainOwner, nullptr);
    Spark::AnimatorComponent* anim = brainOwner->GetComponent<Spark::AnimatorComponent>();
    ASSERT_NE(anim, nullptr);
    anim->SetSpeed(1.0F);

    NoOpEngineContext context{};
    Spark::SceneRenderParams params{};
    Spark::LitSceneSubmitOptions options{};
    const Spark::Matrix4 viewProj = MakeDemoViewProjection();
  world.Rendering().FillLit(context, viewProj, Spark::Vector3{0.0F, 1.55F, 4.2F}, options, params);

    std::size_t brainDraws = 0;
    bool haveReference = false;
    Spark::Array<Spark::Matrix4> reference;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = params.draws[di];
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
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }
    Spark::Utf8String foxPath(SPARK_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Spark::GameWorld world{};
    Spark::SharedPtr<Spark::SkinnedMesh> brainMesh;
    Spark::SharedPtr<Spark::Skeleton> brainSkeleton;
    SetupDemoWithFoxWorld(world, path.CStr(), brainMesh, brainSkeleton, false);

    NoOpEngineContext context{};
    Spark::SceneRenderParams params{};
    Spark::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(
            context,
            MakeDemoViewProjection(),
            Spark::Vector3{0.0F, 1.55F, 4.2F},
            options,
            params);

    Spark::Matrix4 bindPalette[Spark::Skeleton::MaxJoints]{};
    brainSkeleton->BuildBindPosePalette(bindPalette, Spark::Skeleton::MaxJoints);

    std::size_t brainStemDraws = 0;
    std::size_t foxDraws = 0;
    Spark::Array<Spark::Matrix4> brainReference;
    bool haveBrainReference = false;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() == brainMesh.Get()) {
            ++brainStemDraws;
            ASSERT_FALSE(draw.jointPalette.IsEmpty());
            ASSERT_TRUE(static_cast<bool>(draw.jointPaletteShared));
            ASSERT_FALSE(draw.jointPaletteShared->IsEmpty());
            ASSERT_NE(draw.skinnedPaletteHandle, Spark::SceneRenderParams::kInvalidSkinnedPaletteHandle);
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
    std::uint32_t brainStemHandle = Spark::SceneRenderParams::kInvalidSkinnedPaletteHandle;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() != brainMesh.Get()) {
            continue;
        }
        EXPECT_NE(draw.submeshIndex, Spark::kSceneDrawFullSubmesh);
        EXPECT_LT(draw.submeshIndex, brainMesh->GetSubmeshes().GetSize());
        const Spark::Array<Spark::Matrix4>* gpuPalette =
                Spark::SceneSkinnedDrawPalette::ResolveForDraw(draw, &params, params.draws);
        ASSERT_NE(gpuPalette, nullptr);
        EXPECT_EQ(gpuPalette->GetSize(), expectedJoints);
        if (brainStemHandle == Spark::SceneRenderParams::kInvalidSkinnedPaletteHandle) {
            brainStemHandle = draw.skinnedPaletteHandle;
        } else {
            EXPECT_EQ(draw.skinnedPaletteHandle, brainStemHandle);
        }
    }
}

TEST(BrainStemLitSubmitEndToEndTest, DemoExactNoAnimatorAppendSortPartitionPalettes) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(brain.mesh));
    ASSERT_TRUE(static_cast<bool>(brain.skeleton));

    Spark::GameObject* brainStem = world.CreateGameObject();
    Spark::TransformComponent* brainTr = brainStem->AddComponent<Spark::TransformComponent>();
    brainTr->SetUniformScale(2.1F);
    brainTr->SetTranslation({0.0F, 0.03F, 0.0F});
    brainTr->SetRotation(Spark::Quaternion::FromAxisAngle(Spark::Vector3::UnitY, Spark::Pi * 0.15F));
    Spark::GltfAssetBinder::BindSkinnedMesh(*brainStem, brain, Spark::Vector3::One, path.CStr());

    NoOpEngineContext context{};
    Spark::SceneRenderParams params{};
    Spark::LitSceneSubmitOptions options{};
    const Spark::Matrix4 viewProj = MakeDemoViewProjection();
    world.Rendering().FillLit(context, viewProj, Spark::Vector3{0.0F, 1.55F, 4.2F}, options, params);

    Spark::Matrix4 bindPalette[Spark::Skeleton::MaxJoints]{};
    brain.skeleton->BuildBindPosePalette(bindPalette, Spark::Skeleton::MaxJoints);

    std::size_t brainStemDraws = 0;
    Spark::Array<Spark::Matrix4> reference;
    bool haveReference = false;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = params.draws[di];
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
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }
    Spark::Utf8String foxPath(SPARK_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Spark::GameWorld world{};
    Spark::SharedPtr<Spark::SkinnedMesh> brainMesh;
    Spark::SharedPtr<Spark::Skeleton> brainSkeleton;
    SetupDemoWithFoxWorld(world, path.CStr(), brainMesh, brainSkeleton, true);

    Spark::GameObject* brainOwner = nullptr;
    world.Entities().ForEachActive([&](Spark::GameObject* object) {
        if (brainOwner != nullptr || object == nullptr) {
            return;
        }
        if (object->GetComponent<Spark::SkinnedMeshComponent>() != nullptr &&
            object->GetComponent<Spark::SkinnedMeshComponent>()->GetMesh().Get() == brainMesh.Get()) {
            brainOwner = object;
        }
    });
    ASSERT_NE(brainOwner, nullptr);
    if (Spark::AnimatorComponent* anim = brainOwner->GetComponent<Spark::AnimatorComponent>()) {
        anim->SetSpeed(1.0F);
    }

    NoOpEngineContext context{};
    const Spark::Matrix4 viewProj = MakeDemoViewProjection();
    for (int frame = 0; frame < 6; ++frame) {
        const float t = static_cast<float>(frame) * (1.0F / 60.0F);
        world.GetSkinnedAnimationService().BeginSubmitFrame(static_cast<std::uint32_t>(frame + 1U));
        Spark::SceneRenderParams params{};
        Spark::LitSceneSubmitOptions options{};
        world.Rendering().FillLit(
                context,
                viewProj,
                Spark::Vector3{0.0F, 1.55F, 4.2F},
                options,
                params);

        const std::size_t expectedJoints = brainSkeleton->GetJointCount();
        for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
            const Spark::SceneDrawItem& draw = params.draws[di];
            if (draw.skinnedMesh.Get() != brainMesh.Get()) {
                continue;
            }
            ASSERT_FALSE(draw.jointPalette.IsEmpty());
            EXPECT_EQ(draw.jointPalette.GetSize(), expectedJoints);
            const Spark::Array<Spark::Matrix4>* gpuPalette =
                    Spark::SceneSkinnedDrawPalette::ResolveForDraw(draw, &params, params.draws);
            ASSERT_NE(gpuPalette, nullptr);
            EXPECT_EQ(gpuPalette->GetSize(), expectedJoints);
        }
        (void)t;
    }
}

TEST(BrainStemLitSubmitEndToEndTest, WithFoxDemoBVHCullingAllBrainStemSubmeshesGpuResolvable) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }
    Spark::Utf8String foxPath(SPARK_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Spark::GameWorld world{};
    Spark::SharedPtr<Spark::SkinnedMesh> brainMesh;
    Spark::SharedPtr<Spark::Skeleton> brainSkeleton;
    SetupDemoWithFoxWorld(world, path.CStr(), brainMesh, brainSkeleton, false);

    Spark::Scene scene{};
    scene.SetSpatialPartitionKind(Spark::ScenePartitionKind::BoundingVolumeHierarchy);
    scene.ApplySpatialPolicyFromFirstMatchingObject();

    NoOpEngineContext context{};
    Spark::SceneRenderParams params{};
    Spark::LitSceneSubmitOptions options{};
    options.WithSceneForCulling(&scene);
    world.Rendering().FillLit(
            context,
            MakeDemoViewProjection(),
            Spark::Vector3{0.0F, 1.55F, 4.2F},
            options,
            params);

    Spark::Matrix4 bindPalette[Spark::Skeleton::MaxJoints]{};
    brainSkeleton->BuildBindPosePalette(bindPalette, Spark::Skeleton::MaxJoints);

    std::size_t brainStemResolved = 0;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh.Get() != brainMesh.Get()) {
            continue;
        }
        const Spark::Array<Spark::Matrix4>* gpuPalette =
                Spark::SceneSkinnedDrawPalette::ResolveForDraw(draw, &params, params.draws);
        ASSERT_NE(gpuPalette, nullptr);
        ASSERT_FALSE(gpuPalette->IsEmpty());
        EXPECT_TRUE(MatricesNear((*gpuPalette)[0], bindPalette[0], 1.0e-3F));
        ++brainStemResolved;
    }
    EXPECT_EQ(brainStemResolved, 59U);
}

TEST(BrainStemLitSubmitEndToEndTest, AppendSkinnedDrawsReplicatesPaletteAcrossSubmeshes) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(brain.mesh));

    Spark::GameObject* brainStem = world.CreateGameObject();
    Spark::GltfAssetBinder::BindSkinnedMesh(*brainStem, brain, Spark::Vector3::One, path.CStr());
    const Spark::MultiMaterialComponent* multi = brainStem->GetComponent<Spark::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);

    Spark::SceneRenderParams params{};
    const auto findTex = [&](const Spark::SharedPtr<Spark::Texture2D>& /*tex*/,
                             Spark::Vector2* /*uvScale*/,
                             Spark::Vector2* /*uvOffset*/) -> std::int32_t { return -1; };
    Spark::SkinnedSceneDrawMaterialApplicator applicator(params, findTex);

    Spark::SceneDrawItem base{};
    base.mesh = Spark::SceneMeshSlot::Custom;
    base.skinnedMesh = brain.mesh;
    base.albedo = Spark::Vector3::One;
    base.jointPalette.Resize(brain.skeleton->GetJointCount());
    for (std::size_t ji = 0; ji < base.jointPalette.GetSize(); ++ji) {
        base.jointPalette[ji] = Spark::Matrix4::Identity;
        base.jointPalette[ji].m[0] = 3.14159F + static_cast<float>(ji) * 0.001F;
    }

    Spark::Array<Spark::SceneDrawItem> drawList;
    drawList.Reserve(8);
    applicator.AppendSkinnedDraws(drawList, base, *brain.mesh, nullptr, multi);
    ASSERT_EQ(drawList.GetSize(), brain.mesh->GetSubmeshes().GetSize());

    Spark::SceneDrawListSorter::StableSortOpaqueDraws(drawList);
    Spark::SceneRenderParams partitioned{};
    Spark::SceneDrawListSorter::PartitionIntoSceneParams(
            drawList, partitioned, Spark::Vector3{0.0F, 1.55F, 4.2F});

    for (std::size_t di = 0; di < partitioned.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = partitioned.draws[di];
        ASSERT_FALSE(draw.jointPalette.IsEmpty());
        EXPECT_EQ(draw.jointPalette.GetSize(), base.jointPalette.GetSize());
        for (std::size_t ji = 0; ji < base.jointPalette.GetSize(); ++ji) {
            EXPECT_TRUE(MatricesNear(draw.jointPalette[ji], base.jointPalette[ji], 1.0e-5F));
        }
    }
}

namespace {

[[nodiscard]] std::uint32_t MaxInfluenceJointIndex(const Spark::SkinnedMesh& mesh) {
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
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }
    Spark::Utf8String foxPath(SPARK_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Spark::GameWorld world{};
    Spark::SharedPtr<Spark::SkinnedMesh> brainMesh;
    Spark::SharedPtr<Spark::Skeleton> brainSkeleton;
    SetupDemoWithFoxWorld(world, path.CStr(), brainMesh, brainSkeleton, true);

    Spark::GameObject* brainOwner = nullptr;
    world.Entities().ForEachActive([&](Spark::GameObject* object) {
        if (brainOwner != nullptr || object == nullptr) {
            return;
        }
        if (object->GetComponent<Spark::SkinnedMeshComponent>() != nullptr &&
            object->GetComponent<Spark::SkinnedMeshComponent>()->GetMesh().Get() == brainMesh.Get()) {
            brainOwner = object;
        }
    });
    ASSERT_NE(brainOwner, nullptr);
    if (Spark::AnimatorComponent* anim = brainOwner->GetComponent<Spark::AnimatorComponent>()) {
        anim->SetSpeed(1.0F);
    }

    const std::uint32_t brainRequired = MaxInfluenceJointIndex(*brainMesh) + 1U;
    EXPECT_EQ(brainSkeleton->GetJointCount(), brainRequired);

    NoOpEngineContext context{};
    Spark::SceneRenderParams params{};
    Spark::LitSceneSubmitOptions options{};
    world.Rendering().FillLit(
            context,
            MakeDemoViewProjection(),
            Spark::Vector3{0.0F, 1.55F, 4.2F},
            options,
            params);

    Spark::SharedPtr<Spark::SkinnedMesh> foxMesh;
    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = params.draws[di];
        if (draw.skinnedMesh && draw.skinnedMesh.Get() != brainMesh.Get()) {
            foxMesh = draw.skinnedMesh;
            break;
        }
    }
    ASSERT_TRUE(static_cast<bool>(foxMesh));
    const std::uint32_t foxRequired = MaxInfluenceJointIndex(*foxMesh) + 1U;
    EXPECT_NE(foxRequired, brainRequired);

    for (std::size_t di = 0; di < params.draws.GetSize(); ++di) {
        const Spark::SceneDrawItem& draw = params.draws[di];
        if (!draw.skinnedMesh) {
            continue;
        }
        const std::uint32_t required = draw.skinnedMesh.Get() == brainMesh.Get() ? brainRequired : foxRequired;
        const Spark::Array<Spark::Matrix4>* gpuPalette =
                Spark::SceneSkinnedDrawPalette::ResolveForDraw(draw, &params, params.draws);
        ASSERT_NE(gpuPalette, nullptr);
        ASSERT_FALSE(gpuPalette->IsEmpty());
        EXPECT_GE(gpuPalette->GetSize(), static_cast<std::size_t>(required));
    }
}