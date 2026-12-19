#include <gtest/gtest.h>

#include "afire/animation/Skeleton.hpp"
#include "afire/config.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/scene/assets/gltf/GltfSceneLoader.hpp"
#include "afire/scene/assets/gltf/SkinnedGltfMaterialPresenter.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/SkinnedMesh.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/scene/submit/SkinnedAnimationService.hpp"
#include "afire/scene/submit/SkinnedSceneDrawMaterialApplicator.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/scene/submit/detail/SceneSubmitDetail.hpp"
#include <cmath>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

Afire::Vector3 SkinBindVertex(const Afire::SkinnedMesh::Vertex& vertex, const Afire::Matrix4* palette) {
    Afire::Vector4 accumulated{0.0F, 0.0F, 0.0F, 0.0F};
    for (std::size_t ki = 0; ki < 4; ++ki) {
        const float weight = vertex.weights[ki];
        if (weight <= 1.0e-6F) {
            continue;
        }
        const std::uint32_t joint = vertex.joints[ki];
        const Afire::Vector3 skinned = palette[joint].TransformPoint(vertex.position);
        accumulated = accumulated + Afire::Vector4{skinned.x * weight, skinned.y * weight, skinned.z * weight, 0.0F};
    }
    return {accumulated.x, accumulated.y, accumulated.z};
}

}  // namespace

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemMergesAllSkinnedPrimitives) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::AssetLoadOutcome<Afire::SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(loaded.ok) << loaded.errorMessage.CStr();
    ASSERT_TRUE(static_cast<bool>(loaded.value.mesh));
    EXPECT_GT(loaded.value.mesh->GetVertices().GetSize(), 1000U);
    EXPECT_EQ(loaded.value.mesh->GetSubmeshes().GetSize(), 59U);
    EXPECT_GT(loaded.value.materials.GetSize(), 1U);

    std::uint32_t totalIndices = 0;
    for (std::size_t si = 0; si < loaded.value.mesh->GetSubmeshes().GetSize(); ++si) {
        const Afire::MeshSubmesh& sm = loaded.value.mesh->GetSubmeshes()[si];
        EXPECT_GT(sm.indexCount, 0U);
        EXPECT_EQ(sm.indexOffset, totalIndices);
        totalIndices += sm.indexCount;
    }
    EXPECT_EQ(totalIndices, loaded.value.mesh->GetIndices().GetSize());

    Afire::GameObject* owner = world.CreateGameObject();
    owner->AddComponent<Afire::SkinnedMeshComponent>(loaded.value.mesh);
    Afire::GltfAssetBinder::BindSkinnedMesh(*owner, loaded.value, Afire::Vector3::One, path.CStr());
    const Afire::MultiMaterialComponent* multi = owner->GetComponent<Afire::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);
    EXPECT_EQ(multi->GetSlotCount(), loaded.value.materials.GetSize());
    EXPECT_GE(multi->GetSlotCount(), loaded.value.mesh->GetSubmeshes().GetSize());
}

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemSceneImportUsesMultiMaterial) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    Afire::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    ASSERT_TRUE(Afire::GltfAssetBinder::BindFromPath(*owner, path.CStr()));

    const Afire::SkinnedMeshComponent* skinned = nullptr;
    const Afire::MultiMaterialComponent* multi = nullptr;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (object == nullptr) {
            return;
        }
        if (skinned == nullptr) {
            skinned = object->GetComponent<Afire::SkinnedMeshComponent>();
        }
        if (multi == nullptr) {
            multi = object->GetComponent<Afire::MultiMaterialComponent>();
        }
    });
    ASSERT_NE(skinned, nullptr);
    ASSERT_TRUE(static_cast<bool>(skinned->GetMesh()));
    EXPECT_EQ(skinned->GetMesh()->GetSubmeshes().GetSize(), 59U);

    ASSERT_NE(multi, nullptr);
    EXPECT_GT(multi->GetSlotCount(), 1U);

    Afire::SceneRenderParams params{};
    const auto findTexture = [&params](const Afire::SharedPtr<Afire::Texture2D>& texture, Afire::Vector2* uvScale,
                                       Afire::Vector2* uvOffset) -> std::int32_t {
        return Afire::SceneSubmitDetail::FindOrAddSceneTexture(params, texture, uvScale, uvOffset);
    };
    Afire::SkinnedSceneDrawMaterialApplicator applicator(params, findTexture);

    Afire::SceneDrawItem base{};
    Afire::Array<Afire::SceneDrawItem> draws;
    applicator.AppendSkinnedDraws(draws, base, *skinned->GetMesh(), nullptr, multi);
    EXPECT_EQ(draws.GetSize(), 59U);
}

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemAppliesDistinctSlotTintsPerSubmesh) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::AssetLoadOutcome<Afire::SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(loaded.ok);

    Afire::GameObject* owner = world.CreateGameObject();
    Afire::GltfAssetBinder::BindSkinnedMesh(*owner, loaded.value, Afire::Vector3::One, path.CStr());
    const Afire::MultiMaterialComponent* multi = owner->GetComponent<Afire::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);
    EXPECT_EQ(multi->GetSlotCount(), loaded.value.materials.GetSize());

    bool sawNonUnitTint = false;
    for (std::size_t si = 0; si < multi->GetSlotCount(); ++si) {
        const Afire::Vector3& tint = multi->GetSlot(si).tint;
        if (std::fabs(tint.x - 1.0F) > 0.02F || std::fabs(tint.y - 1.0F) > 0.02F || std::fabs(tint.z - 1.0F) > 0.02F) {
            sawNonUnitTint = true;
            break;
        }
    }
    EXPECT_TRUE(sawNonUnitTint);

    Afire::SceneRenderParams params{};
    const auto findTexture = [&params](const Afire::SharedPtr<Afire::Texture2D>& texture, Afire::Vector2* uvScale,
                                       Afire::Vector2* uvOffset) -> std::int32_t {
        return Afire::SceneSubmitDetail::FindOrAddSceneTexture(params, texture, uvScale, uvOffset);
    };
    Afire::SkinnedSceneDrawMaterialApplicator applicator(params, findTexture);

    const Afire::Array<Afire::MeshSubmesh>& submeshes = loaded.value.mesh->GetSubmeshes();
    Afire::SceneDrawItem base{};
    Afire::Array<Afire::SceneDrawItem> draws;
    applicator.AppendSkinnedDraws(draws, base, *loaded.value.mesh, nullptr, multi);
    ASSERT_EQ(draws.GetSize(), submeshes.GetSize());

    for (std::size_t di = 0; di < draws.GetSize(); ++di) {
        const std::uint32_t materialIndex = submeshes[di].materialIndex;
        ASSERT_LT(materialIndex, multi->GetSlotCount());
        const Afire::Vector3& tint = multi->GetSlot(materialIndex).tint;
        EXPECT_NEAR(draws[di].albedo.x, tint.x, 0.001F);
        EXPECT_NEAR(draws[di].albedo.y, tint.y, 0.001F);
        EXPECT_NEAR(draws[di].albedo.z, tint.z, 0.001F);
    }
}

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemClipZeroTimeIsNotBindPose) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::AssetLoadOutcome<Afire::SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(loaded.ok);
    ASSERT_TRUE(static_cast<bool>(loaded.value.skeleton));

    Afire::Matrix4 bindPalette[Afire::Skeleton::MaxJoints]{};
    loaded.value.skeleton->BuildBindPosePalette(bindPalette, Afire::Skeleton::MaxJoints);

    Afire::Array<Afire::Transform> clipPose;
    loaded.value.skeleton->SampleClipPose(0U, 0.0F, clipPose);
    Afire::Matrix4 clipPalette[Afire::Skeleton::MaxJoints]{};
    loaded.value.skeleton->BuildPaletteFromPose(clipPose, clipPalette, Afire::Skeleton::MaxJoints);

    float maxJointDiff = 0.0F;
    for (std::uint32_t ji = 0; ji < loaded.value.skeleton->GetJointCount(); ++ji) {
        for (int ki = 0; ki < 16; ++ki) {
            maxJointDiff = std::max(maxJointDiff, std::fabs(bindPalette[ji].m[ki] - clipPalette[ji].m[ki]));
        }
    }

    const Afire::Array<Afire::SkinnedMesh::Vertex>& vertices = loaded.value.mesh->GetVertices();
    float maxSkinnedPosDiff = 0.0F;
    const std::size_t stride = std::max<std::size_t>(1U, vertices.GetSize() / 64U);
    for (std::size_t vi = 0; vi < vertices.GetSize(); vi += stride) {
        const Afire::Vector3 bindSkinned = SkinBindVertex(vertices[vi], bindPalette);
        const Afire::Vector3 clipSkinned = SkinBindVertex(vertices[vi], clipPalette);
        const Afire::Vector3 delta = bindSkinned - clipSkinned;
        maxSkinnedPosDiff = std::max(maxSkinnedPosDiff, delta.Length());
    }

    EXPECT_GT(maxJointDiff, 0.05F);
    EXPECT_GT(maxSkinnedPosDiff, 0.05F);
}

TEST(GltfSkinnedMultiPrimitiveTest, PausedAnimatorUsesBindPoseNotClipZero) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset loaded = world.Assets().LoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(static_cast<bool>(loaded.skeleton));

    Afire::GameObject* owner = world.CreateGameObject();
    owner->AddComponent<Afire::AnimatorComponent>(loaded.skeleton, 0U, 0.0F);
    const Afire::SkinnedMeshComponent* mesh = owner->AddComponent<Afire::SkinnedMeshComponent>(loaded.mesh);

    Afire::Matrix4 bindPalette[Afire::Skeleton::MaxJoints]{};
    loaded.skeleton->BuildBindPosePalette(bindPalette, Afire::Skeleton::MaxJoints);

    Afire::Array<Afire::Matrix4> resolvedPalette;
    Afire::SkinnedAnimationService& service = world.GetSkinnedAnimationService();
    service.ResetPolicyToDefaults();
    service.BeginSubmitFrame(1U);
    ASSERT_TRUE(service.TryResolvePalette(*mesh, owner->GetComponent<Afire::AnimatorComponent>(), resolvedPalette, 128));
    ASSERT_EQ(resolvedPalette.GetSize(), loaded.skeleton->GetJointCount());

    for (std::size_t ji = 0; ji < resolvedPalette.GetSize(); ++ji) {
        for (int ki = 0; ki < 16; ++ki) {
            EXPECT_NEAR(resolvedPalette[ji].m[ki], bindPalette[ji].m[ki], 1.0e-4F);
        }
    }
}

TEST(GltfSkinnedMultiPrimitiveTest, BrainStemBindPosePaletteSkinsToStoredVertices) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::AssetLoadOutcome<Afire::SkinnedGltfAsset> loaded = world.Assets().TryLoadSkinnedGltf(path.CStr());
    ASSERT_TRUE(loaded.ok);
    ASSERT_TRUE(static_cast<bool>(loaded.value.skeleton));

    Afire::Matrix4 palette[Afire::Skeleton::MaxJoints]{};
    loaded.value.skeleton->BuildBindPosePalette(palette, Afire::Skeleton::MaxJoints);

    const Afire::Array<Afire::SkinnedMesh::Vertex>& vertices = loaded.value.mesh->GetVertices();
    const std::size_t stride = std::max<std::size_t>(1U, vertices.GetSize() / 128U);
    for (std::size_t vi = 0; vi < vertices.GetSize(); vi += stride) {
        const Afire::Vector3 skinned = SkinBindVertex(vertices[vi], palette);
        const Afire::Vector3& stored = vertices[vi].position;
        EXPECT_NEAR(skinned.x, stored.x, 2.0e-2F);
        EXPECT_NEAR(skinned.y, stored.y, 2.0e-2F);
        EXPECT_NEAR(skinned.z, stored.z, 2.0e-2F);
    }
}

TEST(GltfSkinnedMultiPrimitiveTest, SceneDocumentSkinnedMeshMatchesPrimitiveCount) {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/BrainStem.glb");
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "BrainStem.glb not available";
    }

    const Afire::AssetLoadOutcome<Afire::GltfSceneDocument> outcome = Afire::GltfSceneLoader::TryLoadFromFile(path.CStr());
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    ASSERT_FALSE(outcome.value.skinnedMeshes.IsEmpty());
    EXPECT_EQ(outcome.value.skinnedMeshes[0]->GetSubmeshes().GetSize(), 59U);
}