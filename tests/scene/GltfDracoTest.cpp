#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"
#include "afire/scene/assets/gltf/GltfContentClassifier.hpp"
#include "afire/scene/assets/gltf/GltfSceneDocument.hpp"
#include "afire/scene/assets/gltf/GltfSceneLoader.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

Afire::Utf8String AvocadoDracoPath() {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/AvocadoDraco/Avocado.gltf");
    return path;
}

}  // namespace

TEST(GltfDracoTest, ClassifierDetectsDracoCompression) {
    const Afire::Utf8String path = AvocadoDracoPath();
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "AvocadoDraco.gltf not available";
    }

    const Afire::GltfContentClassifier::ProbeResult probe = Afire::GltfContentClassifier::ProbeFile(path.CStr());
    ASSERT_TRUE(probe.parseOk);
    EXPECT_TRUE(probe.compression.draco);
    EXPECT_EQ(probe.kind, Afire::GltfContentKind::Rigid);
}

TEST(GltfDracoTest, SceneLoaderDecodesDracoMesh) {
    const Afire::Utf8String path = AvocadoDracoPath();
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "AvocadoDraco.gltf not available";
    }

#if !AFIRE_ENABLE_GLTF_DRACO
    GTEST_SKIP() << "AFIRE_ENABLE_GLTF_DRACO is disabled";
#endif

    const Afire::AssetLoadOutcome<Afire::GltfSceneDocument> outcome =
            Afire::GltfSceneLoader::TryLoadFromFile(path.CStr());
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    ASSERT_FALSE(outcome.value.meshes.IsEmpty());
    EXPECT_GT(outcome.value.meshes[0]->GetVertices().GetSize(), 0U);
    EXPECT_GT(outcome.value.meshes[0]->GetIndices().GetSize(), 0U);
}

TEST(GltfDracoTest, BindFromPathImportsDracoAsset) {
    const Afire::Utf8String path = AvocadoDracoPath();
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "AvocadoDraco.gltf not available";
    }

#if !AFIRE_ENABLE_GLTF_DRACO
    GTEST_SKIP() << "AFIRE_ENABLE_GLTF_DRACO is disabled";
#endif

    Afire::GameWorld world{};
    Afire::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    ASSERT_TRUE(Afire::GltfAssetBinder::BindFromPath(*owner, path.CStr()));

    const Afire::MeshComponent* mesh = owner->GetComponent<Afire::MeshComponent>();
    ASSERT_NE(mesh, nullptr);
    EXPECT_GT(mesh->GetMesh()->GetVertices().GetSize(), 0U);
}
