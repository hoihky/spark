#include <gtest/gtest.h>

#include "spark/animation/Skeleton.hpp"
#include "spark/config.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "spark/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/scene/assets/gltf/GltfAssetBindings.hpp"
#include "spark/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "spark/scene/assets/gltf/GltfSceneLoader.hpp"
#include "spark/scene/assets/gltf/SkinnedGltfMaterialPresenter.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"
#include "spark/ecs/components/animation/AnimatorComponent.hpp"
#include "spark/scene/submit/SkinnedAnimationService.hpp"
#include "spark/scene/submit/SkinnedSceneDrawMaterialApplicator.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/math/Vector4.hpp"
#include "spark/scene/submit/detail/SceneSubmitDetail.hpp"
#include <cmath>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

Spark::Vector3 SkinBindVertex(const Spark::SkinnedMesh::Vertex& vertex, const Spark::Matrix4* palette) {
    Spark::Vector4 accumulated{0.0F, 0.0F, 0.0F, 0.0F};
    for (std::size_t ki = 0; ki < 4; ++ki) {
        const float weight = vertex.weights[ki];
        if (weight <= 1.0e-6F) {
            continue;
        }
        const std::uint32_t joint = vertex.joints[ki];
        const Spark::Vector3 skinned = palette[joint].TransformPoint(vertex.position);
        accumulated = accumulated + Spark::Vector4{skinned.x * weight, skinned.y * weight, skinned.z * weight, 0.0F};
    }
    return {accumulated.x, accumulated.y, accumulated.z};
}

}  // namespace

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemMergesAllSkinnedPrimitives) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::AssetLoadOutcome<Spark::SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(loaded.ok) << loaded.errorMessage.CStr();
    ASSERT_TRUE(static_cast<bool>(loaded.value.mesh));
    EXPECT_GT(loaded.value.mesh->GetVertices().GetSize(), 1000U);
    EXPECT_EQ(loaded.value.mesh->GetSubmeshes().GetSize(), 59U);
    EXPECT_GT(loaded.value.materials.GetSize(), 1U);

    std::uint32_t totalIndices = 0;
    for (std::size_t si = 0; si < loaded.value.mesh->GetSubmeshes().GetSize(); ++si) {
        const Spark::MeshSubmesh& sm = loaded.value.mesh->GetSubmeshes()[si];
        EXPECT_GT(sm.indexCount, 0U);
        EXPECT_EQ(sm.indexOffset, totalIndices);
        totalIndices += sm.indexCount;
    }
    EXPECT_EQ(totalIndices, loaded.value.mesh->GetIndices().GetSize());

    Spark::GameObject* owner = world.CreateGameObject();
    owner->AddComponent<Spark::SkinnedMeshComponent>(loaded.value.mesh);
    Spark::GltfAssetBinder::BindSkinnedMesh(*owner, loaded.value, Spark::Vector3::One, path.CStr());
    const Spark::MultiMaterialComponent* multi = owner->GetComponent<Spark::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);
    EXPECT_EQ(multi->GetSlotCount(), loaded.value.materials.GetSize());
    EXPECT_GE(multi->GetSlotCount(), loaded.value.mesh->GetSubmeshes().GetSize());
}

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemSceneImportUsesMultiMaterial) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    Spark::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    ASSERT_TRUE(Spark::GltfAssetBinder::BindFromPath(*owner, path.CStr()));

    const Spark::SkinnedMeshComponent* skinned = nullptr;
    const Spark::MultiMaterialComponent* multi = nullptr;
    world.Entities().ForEach([&](Spark::GameObject* object) {
        if (object == nullptr) {
            return;
        }
        if (skinned == nullptr) {
            skinned = object->GetComponent<Spark::SkinnedMeshComponent>();
        }
        if (multi == nullptr) {
            multi = object->GetComponent<Spark::MultiMaterialComponent>();
        }
    });
    ASSERT_NE(skinned, nullptr);
    ASSERT_TRUE(static_cast<bool>(skinned->GetMesh()));
    EXPECT_EQ(skinned->GetMesh()->GetSubmeshes().GetSize(), 59U);

    ASSERT_NE(multi, nullptr);
    EXPECT_GT(multi->GetSlotCount(), 1U);

    Spark::SceneRenderParams params{};
    const auto findTexture = [&params](const Spark::SharedPtr<Spark::Texture2D>& texture, Spark::Vector2* uvScale,
                                       Spark::Vector2* uvOffset) -> std::int32_t {
        return Spark::SceneSubmitDetail::FindOrAddSceneTexture(params, texture, uvScale, uvOffset);
    };
    Spark::SkinnedSceneDrawMaterialApplicator applicator(params, findTexture);

    Spark::SceneDrawItem base{};
    Spark::Array<Spark::SceneDrawItem> draws;
    applicator.AppendSkinnedDraws(draws, base, *skinned->GetMesh(), nullptr, multi);
    EXPECT_EQ(draws.GetSize(), 59U);
}

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemAppliesDistinctSlotTintsPerSubmesh) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::AssetLoadOutcome<Spark::SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(loaded.ok);

    Spark::GameObject* owner = world.CreateGameObject();
    Spark::GltfAssetBinder::BindSkinnedMesh(*owner, loaded.value, Spark::Vector3::One, path.CStr());
    const Spark::MultiMaterialComponent* multi = owner->GetComponent<Spark::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);
    EXPECT_EQ(multi->GetSlotCount(), loaded.value.materials.GetSize());

    bool sawNonUnitTint = false;
    for (std::size_t si = 0; si < multi->GetSlotCount(); ++si) {
        const Spark::Vector3& tint = multi->GetSlot(si).tint;
        if (std::fabs(tint.x - 1.0F) > 0.02F || std::fabs(tint.y - 1.0F) > 0.02F || std::fabs(tint.z - 1.0F) > 0.02F) {
            sawNonUnitTint = true;
            break;
        }
    }
    EXPECT_TRUE(sawNonUnitTint);

    Spark::SceneRenderParams params{};
    const auto findTexture = [&params](const Spark::SharedPtr<Spark::Texture2D>& texture, Spark::Vector2* uvScale,
                                       Spark::Vector2* uvOffset) -> std::int32_t {
        return Spark::SceneSubmitDetail::FindOrAddSceneTexture(params, texture, uvScale, uvOffset);
    };
    Spark::SkinnedSceneDrawMaterialApplicator applicator(params, findTexture);

    const Spark::Array<Spark::MeshSubmesh>& submeshes = loaded.value.mesh->GetSubmeshes();
    Spark::SceneDrawItem base{};
    Spark::Array<Spark::SceneDrawItem> draws;
    applicator.AppendSkinnedDraws(draws, base, *loaded.value.mesh, nullptr, multi);
    ASSERT_EQ(draws.GetSize(), submeshes.GetSize());

    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        const std::uint32_t materialIndex = submeshes[di].materialIndex;
        ASSERT_LT(materialIndex, multi->GetSlotCount());
        const Spark::Vector3& tint = multi->GetSlot(materialIndex).tint;
        EXPECT_NEAR(draws[di].albedo.x, tint.x, 0.001F);
        EXPECT_NEAR(draws[di].albedo.y, tint.y, 0.001F);
        EXPECT_NEAR(draws[di].albedo.z, tint.z, 0.001F);
    }
}

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemClipZeroTimeIsNotBindPose) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::AssetLoadOutcome<Spark::SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(loaded.ok);
    ASSERT_TRUE(static_cast<bool>(loaded.value.skeleton));

    Spark::Matrix4 bindPalette[Spark::Skeleton::MaxJoints]{};
    loaded.value.skeleton->BuildBindPosePalette(bindPalette, Spark::Skeleton::MaxJoints);

    Spark::Array<Spark::Transform> clipPose;
    loaded.value.skeleton->SampleClipPose(0U, 0.0F, clipPose);
    Spark::Matrix4 clipPalette[Spark::Skeleton::MaxJoints]{};
    loaded.value.skeleton->BuildPaletteFromPose(clipPose, clipPalette, Spark::Skeleton::MaxJoints);

    float maxJointDiff = 0.0F;
    for (std::uint32_t ji = 0; ji < loaded.value.skeleton->GetJointCount(); ++ji) {
        for (int ki = 0; ki < 16; ++ki) {
            maxJointDiff = std::max(maxJointDiff, std::fabs(bindPalette[ji].m[ki] - clipPalette[ji].m[ki]));
        }
    }

    const Spark::Array<Spark::SkinnedMesh::Vertex>& vertices = loaded.value.mesh->GetVertices();
    float maxSkinnedPosDiff = 0.0F;
    const std::size_t stride = std::max<std::size_t>(1U, vertices.GetSize() / 64U);
    for (std::size_t vi = 0; vi < vertices.GetSize(); vi += stride) {
        const Spark::Vector3 bindSkinned = SkinBindVertex(vertices[vi], bindPalette);
        const Spark::Vector3 clipSkinned = SkinBindVertex(vertices[vi], clipPalette);
        const Spark::Vector3 delta = bindSkinned - clipSkinned;
        maxSkinnedPosDiff = std::max(maxSkinnedPosDiff, delta.Length());
    }

    EXPECT_GT(maxJointDiff, 0.05F);
    EXPECT_GT(maxSkinnedPosDiff, 0.05F);
}

TEST(GltfSkinnedMultiPrimitiveTest, PausedAnimatorUsesBindPoseNotClipZero) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::SkinnedGltfAsset loaded = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(loaded.skeleton));

    Spark::GameObject* owner = world.CreateGameObject();
    owner->AddComponent<Spark::AnimatorComponent>(loaded.skeleton, 0U, 0.0F);
    const Spark::SkinnedMeshComponent* mesh = owner->AddComponent<Spark::SkinnedMeshComponent>(loaded.mesh);

    Spark::Matrix4 bindPalette[Spark::Skeleton::MaxJoints]{};
    loaded.skeleton->BuildBindPosePalette(bindPalette, Spark::Skeleton::MaxJoints);

    Spark::Array<Spark::Matrix4> resolvedPalette;
    Spark::SkinnedAnimationService& service = world.GetSkinnedAnimationService();
    service.ResetPolicyToDefaults();
    service.BeginSubmitFrame(1U);
    ASSERT_TRUE(service.TryResolvePalette(*mesh, owner->GetComponent<Spark::AnimatorComponent>(), resolvedPalette, 128));
    ASSERT_EQ(resolvedPalette.GetSize(), loaded.skeleton->GetJointCount());

    for (std::size_t ji = 0; ji < resolvedPalette.GetSize(); ++ji) {
        for (int ki = 0; ki < 16; ++ki) {
            EXPECT_NEAR(resolvedPalette[ji].m[ki], bindPalette[ji].m[ki], 1.0e-4F);
        }
    }
}

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemBindPosePaletteSkinsToStoredVertices) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::AssetLoadOutcome<Spark::SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(loaded.ok);
    ASSERT_TRUE(static_cast<bool>(loaded.value.skeleton));

    Spark::Matrix4 palette[Spark::Skeleton::MaxJoints]{};
    loaded.value.skeleton->BuildBindPosePalette(palette, Spark::Skeleton::MaxJoints);

    const Spark::Array<Spark::SkinnedMesh::Vertex>& vertices = loaded.value.mesh->GetVertices();
    const std::size_t stride = std::max<std::size_t>(1U, vertices.GetSize() / 128U);
    for (std::size_t vi = 0; vi < vertices.GetSize(); vi += stride) {
        const Spark::Vector3 skinned = SkinBindVertex(vertices[vi], palette);
        const Spark::Vector3& stored = vertices[vi].position;
        EXPECT_NEAR(skinned.x, stored.x, 2.0e-2F);
        EXPECT_NEAR(skinned.y, stored.y, 2.0e-2F);
        EXPECT_NEAR(skinned.z, stored.z, 2.0e-2F);
    }
}

TEST(GltfSkinnedMultiPrimitiveTest, SceneDocumentSkinnedMeshMatchesPrimitiveCount) {
    Spark::Utf8String path(SPARK_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    const Spark::AssetLoadOutcome<Spark::GltfSceneDocument> outcome = Spark::GltfSceneLoader::TryLoadFromFile(path.CStr());
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    ASSERT_FALSE(outcome.value.skinnedMeshes.IsEmpty());
    EXPECT_EQ(outcome.value.skinnedMeshes[0]->GetSubmeshes().GetSize(), 59U);
}