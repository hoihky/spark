#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/scene/assets/AssetLoadOutcome.hpp"
#include "afire/scene/assets/gltf/GltfContentClassifier.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"
#include "afire/scene/material/GltfMaterial.hpp"

#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

}  // namespace

TEST(GltfDisplayCompatibilityTest, FactorOnlyMaterialHasPresentationContent) {
    Afire::GltfMaterial material{};
    material.baseColorFactor = {0.2F, 0.6F, 0.9F};
    material.metallicFactor = 0.35F;
    material.roughnessFactor = 0.75F;
    EXPECT_FALSE(material.HasAnyTexture());
    EXPECT_TRUE(material.HasScalarPresentation());
    EXPECT_TRUE(material.HasPresentationContent());
}

TEST(GltfDisplayCompatibilityTest, DefaultMaterialHasNoScalarPresentation) {
    Afire::GltfMaterial material{};
    EXPECT_FALSE(material.HasScalarPresentation());
    EXPECT_FALSE(material.HasPresentationContent());
}

TEST(GltfDisplayCompatibilityTest, ClassifiesRigidAndSkinnedAssets) {
    Afire::Utf8String helmetPath(AFIRE_ASSETS_DIR);
    helmetPath.AppendUtf8("/models/DamagedHelmet.glb");
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");

    if (!IsRegularFile(helmetPath.CStr()) || !IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Sample glTF assets not available";
    }

    const Afire::GltfContentClassifier::ProbeResult helmet = Afire::GltfContentClassifier::ProbeFile(helmetPath.CStr());
    ASSERT_TRUE(helmet.parseOk);
    EXPECT_EQ(helmet.kind, Afire::GltfContentKind::Rigid);

    const Afire::GltfContentClassifier::ProbeResult fox = Afire::GltfContentClassifier::ProbeFile(foxPath.CStr());
    ASSERT_TRUE(fox.parseOk);
    EXPECT_EQ(fox.kind, Afire::GltfContentKind::Skinned);
}

TEST(GltfDisplayCompatibilityTest, SheenChairMaterialsLoadSheenExtension) {
    Afire::Utf8String chairPath(AFIRE_ASSETS_DIR);
    chairPath.AppendUtf8("/models/SheenChair.glb");
    if (!IsRegularFile(chairPath.CStr())) {
        GTEST_SKIP() << "SheenChair.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::AssetLoadOutcome<Afire::GltfAsset> loaded = world.Assets().TryLoadGltf(chairPath.CStr());
    ASSERT_TRUE(loaded.ok) << loaded.errorMessage.CStr();
    ASSERT_TRUE(static_cast<bool>(loaded.value.mesh));

    Afire::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    Afire::GltfAssetBinder::BindRigidMesh(
            *owner, loaded.value, Afire::SceneMeshSlot::Custom, Afire::Vector3::One, chairPath.CStr());
    const Afire::MultiMaterialComponent* multi = owner->GetComponent<Afire::MultiMaterialComponent>();
    ASSERT_NE(multi, nullptr);
    ASSERT_GT(multi->GetSlotCount(), 0U);

    bool anySheen = false;
    for (std::size_t i = 0; i < multi->GetSlotCount(); ++i) {
        const Afire::MultiMaterialComponent::Slot& slot = multi->GetSlot(i);
        if (slot.gltfExtensions.HasSheen()) {
            anySheen = true;
            break;
        }
    }
    EXPECT_TRUE(anySheen);
}

TEST(GltfDisplayCompatibilityTest, RigidLoaderRejectsSkinnedFile) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::AssetLoadOutcome<Afire::GltfAsset> outcome = world.Assets().TryLoadGltf(foxPath.CStr());
    EXPECT_FALSE(outcome.ok);
    EXPECT_FALSE(outcome.errorMessage.IsEmpty());
}
