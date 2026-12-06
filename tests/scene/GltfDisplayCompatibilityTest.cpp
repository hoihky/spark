#include <gtest/gtest.h>

#include "spark/config.hpp"
#include "spark/scene/assets/AssetLoadOutcome.hpp"
#include "spark/scene/assets/gltf/GltfContentClassifier.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/scene/assets/gltf/GltfAssetBindings.hpp"
#include "spark/scene/material/GltfMaterial.hpp"

#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

}  // namespace

TEST(GltfDisplayCompatibilityTest, FactorOnlyMaterialHasPresentationContent) {
    Spark::GltfMaterial material{};
    material.baseColorFactor = {0.2F, 0.6F, 0.9F};
    material.metallicFactor = 0.35F;
    material.roughnessFactor = 0.75F;
    EXPECT_FALSE(material.HasAnyTexture());
    EXPECT_TRUE(material.HasScalarPresentation());
    EXPECT_TRUE(material.HasPresentationContent());
}

TEST(GltfDisplayCompatibilityTest, DefaultMaterialHasNoScalarPresentation) {
    Spark::GltfMaterial material{};
    EXPECT_FALSE(material.HasScalarPresentation());
    EXPECT_FALSE(material.HasPresentationContent());
}

TEST(GltfDisplayCompatibilityTest, ClassifiesRigidAndSkinnedAssets) {
    Spark::Utf8String helmetPath(SPARK_ASSETS_DIR);
    helmetPath.AppendUtf8("/models/DamagedHelmet.glb");
    Spark::Utf8String foxPath(SPARK_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");

    if (!IsRegularFile(helmetPath.CStr()) || !IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Sample glTF assets not available";
    }

    const Spark::GltfContentClassifier::ProbeResult helmet = Spark::GltfContentClassifier::ProbeFile(helmetPath.CStr());
    ASSERT_TRUE(helmet.parseOk);
    EXPECT_EQ(helmet.kind, Spark::GltfContentKind::Rigid);

    const Spark::GltfContentClassifier::ProbeResult fox = Spark::GltfContentClassifier::ProbeFile(foxPath.CStr());
    ASSERT_TRUE(fox.parseOk);
    EXPECT_EQ(fox.kind, Spark::GltfContentKind::Skinned);
}

TEST(GltfDisplayCompatibilityTest, SheenChairMaterialsLoadSheenExtension) {
    Spark::Utf8String chairPath(SPARK_ASSETS_DIR);
    chairPath.AppendUtf8("/models/SheenChair.glb");
    if (!IsRegularFile(chairPath.CStr())) {
        GTEST_SKIP() << "SheenChair.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::AssetLoadOutcome<Spark::GltfAsset> loaded = world.Assets().TryLoadGltf(chairPath.CStr());
    ASSERT_TRUE(loaded.ok) << loaded.errorMessage.CStr();
    ASSERT_TRUE(static_cast<bool>(loaded.value.mesh));

    Spark::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    Spark::GltfAssetBinder::BindRigidMesh(
            *owner, loaded.value, Spark::SceneMeshSlot::Custom, Spark::Vector3::One, chairPath.CStr());
    const Spark::MultiMaterialComponent* multi = owner->GetComponent<Spark::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);
    ASSERT_GT(multi->GetSlotCount(), 0U);

    bool anySheen = false;
    for (std::size_t i = 0; i < multi->GetSlotCount(); ++i) {
        const Spark::MultiMaterialComponent::Slot& slot = multi->GetSlot(i);
        if (slot.gltfExtensions.HasSheen()) {
            anySheen = true;
            break;
        }
    }
    EXPECT_TRUE(anySheen);
}

TEST(GltfDisplayCompatibilityTest, RigidLoaderRejectsSkinnedFile) {
    Spark::Utf8String foxPath(SPARK_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::AssetLoadOutcome<Spark::GltfAsset> outcome = world.Assets().TryLoadGltf(foxPath.CStr());
    EXPECT_FALSE(outcome.ok);
    EXPECT_FALSE(outcome.errorMessage.IsEmpty());
}
