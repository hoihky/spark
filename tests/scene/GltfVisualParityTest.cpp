#include <gtest/gtest.h>

#include "afire/animation/Skeleton.hpp"
#include "afire/config.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/render/scene/SceneShadingModel.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"
#include "afire/scene/assets/gltf/GltfPrimitiveDecoder.hpp"
#include "afire/scene/assets/gltf/GltfSceneLoader.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/material/GltfMaterial.hpp"

#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

}  // namespace

TEST(GltfVisualParityTest, ChronographWatchSceneImportBindsMaterials) {
    Afire::Utf8String watchPath(AFIRE_ASSETS_DIR);
    watchPath.AppendUtf8("/models/ChronographWatch.glb");
    if (!IsRegularFile(watchPath.CStr())) {
        GTEST_SKIP() << "ChronographWatch.glb not available";
    }

    Afire::GameWorld world{};
    Afire::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    ASSERT_TRUE(Afire::GltfAssetBinder::BindFromPathAsChild(*owner, watchPath.CStr()));

    int meshCount = 0;
    int materialCount = 0;
    int multiMaterialCount = 0;
    int texturedMaterialCount = 0;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (object == nullptr) {
            return;
        }
        if (object->GetComponent<Afire::MeshComponent>() != nullptr) {
            ++meshCount;
        }
        if (const Afire::MaterialComponent* material = object->GetComponent<Afire::MaterialComponent>()) {
            ++materialCount;
            if (static_cast<bool>(material->GetBaseColorTexture())) {
                ++texturedMaterialCount;
            }
        }
        if (object->GetComponent<Afire::MultiMaterialComponent>() != nullptr) {
            ++multiMaterialCount;
        }
    });

    EXPECT_GT(meshCount, 0);
    EXPECT_GT(materialCount + multiMaterialCount, 0);
    EXPECT_GT(texturedMaterialCount, 0);

    int meshesMissingMaterial = 0;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (object == nullptr || object->GetComponent<Afire::MeshComponent>() == nullptr) {
            return;
        }
        if (object->GetComponent<Afire::MaterialComponent>() == nullptr &&
            object->GetComponent<Afire::MultiMaterialComponent>() == nullptr) {
            ++meshesMissingMaterial;
        }
    });
    EXPECT_EQ(meshesMissingMaterial, 0);
}

TEST(GltfVisualParityTest, ChronographWatchRigidLoaderBindsMaterials) {
    Afire::Utf8String watchPath(AFIRE_ASSETS_DIR);
    watchPath.AppendUtf8("/models/ChronographWatch.glb");
    if (!IsRegularFile(watchPath.CStr())) {
        GTEST_SKIP() << "ChronographWatch.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::AssetLoadOutcome<Afire::GltfAsset> loaded = world.Assets().TryLoadGltf(watchPath.CStr());
    ASSERT_TRUE(loaded.ok) << loaded.errorMessage.CStr();
    ASSERT_TRUE(static_cast<bool>(loaded.value.mesh));

    Afire::GameObject* owner = world.CreateGameObject();
    Afire::GltfAssetBinder::BindRigidMesh(
            *owner, loaded.value, Afire::SceneMeshSlot::Custom, Afire::Vector3::One, watchPath.CStr());

    const Afire::MaterialComponent* material = owner->GetComponent<Afire::MaterialComponent>();
    const Afire::MultiMaterialComponent* multi = owner->GetComponent<Afire::MultiMaterialComponent>();
    EXPECT_TRUE(material != nullptr || multi != nullptr);
}

TEST(GltfVisualParityTest, SkeletonJointBudgetRaisedTo128) {
    EXPECT_EQ(Afire::Skeleton::MaxJoints, 128U);
}

TEST(GltfVisualParityTest, UnlitShadingModelExists) {
    EXPECT_EQ(static_cast<int>(Afire::SceneShadingModel::Unlit), 2);
}

TEST(GltfVisualParityTest, FoxBindFromPathUsesSceneSkinnedImport) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    Afire::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    ASSERT_TRUE(Afire::GltfAssetBinder::BindFromPath(*owner, foxPath.CStr()));

    int skinnedCount = 0;
    world.Entities().ForEach([&](Afire::GameObject* object) {
        if (object != nullptr && object->GetComponent<Afire::SkinnedMeshComponent>() != nullptr) {
            ++skinnedCount;
        }
    });
    EXPECT_GE(skinnedCount, 1);
}

TEST(GltfVisualParityTest, SceneDocumentLoadsSkinnedMeshesForFox) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    const Afire::AssetLoadOutcome<Afire::GltfSceneDocument> outcome =
            Afire::GltfSceneLoader::TryLoadFromFile(foxPath.CStr());
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    EXPECT_FALSE(outcome.value.skinnedMeshes.IsEmpty());
    EXPECT_FALSE(outcome.value.skeletons.IsEmpty());
    EXPECT_GT(outcome.value.skinnedMeshes[0]->GetVertices().GetSize(), 0U);
}

TEST(GltfVisualParityTest, DecodedPrimitiveSupportsColorAndSecondUv) {
    Afire::GltfDecodedPrimitive primitive{};
    primitive.positions.PushBack({0.0F, 0.0F, 0.0F});
    primitive.texcoords.PushBack({0.1F, 0.2F});
    primitive.texcoords1.PushBack({0.3F, 0.4F});
    primitive.colors.PushBack({0.5F, 0.6F, 0.7F, 1.0F});
    EXPECT_EQ(primitive.texcoords1.GetSize(), 1U);
    EXPECT_EQ(primitive.colors.GetSize(), 1U);
}

TEST(GltfVisualParityTest, GltfMaterialStoresPerMapUvMetadata) {
    Afire::GltfMaterial material{};
    material.baseColorUv.texCoordSet = 1;
    material.baseColorUv.uvScale = {2.0F, 3.0F};
    material.baseColorUv.uvOffset = {0.1F, 0.2F};
    material.baseColorUv.uvRotation = 0.5F;
    material.unlit = true;
    EXPECT_EQ(material.baseColorUv.texCoordSet, 1U);
    EXPECT_TRUE(material.unlit);
}
