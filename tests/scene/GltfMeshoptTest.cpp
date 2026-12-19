#include <gtest/gtest.h>

#include "afire/config.hpp"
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

Afire::Utf8String MeshoptCubePath() {
    Afire::Utf8String path(AFIRE_ASSETS_DIR);
    path.AppendUtf8("/models/MeshoptCubeTest/MeshoptCubeTest.gltf");
    return path;
}

}  // namespace

TEST(GltfMeshoptTest, ClassifierDetectsMeshoptCompression) {
    const Afire::Utf8String path = MeshoptCubePath();
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "MeshoptCubeTest.gltf not available";
    }

    const Afire::GltfContentClassifier::ProbeResult probe = Afire::GltfContentClassifier::ProbeFile(path.CStr());
    ASSERT_TRUE(probe.parseOk);
    EXPECT_TRUE(probe.compression.meshopt);
}

TEST(GltfMeshoptTest, SceneLoaderDecodesMeshoptAsset) {
    const Afire::Utf8String path = MeshoptCubePath();
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "MeshoptCubeTest.gltf not available";
    }

#if !AFIRE_ENABLE_GLTF_MESHOPT
    GTEST_SKIP() << "AFIRE_ENABLE_GLTF_MESHOPT is disabled";
#endif

    const Afire::AssetLoadOutcome<Afire::GltfSceneDocument> outcome =
            Afire::GltfSceneLoader::TryLoadFromFile(path.CStr());
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    ASSERT_FALSE(outcome.value.meshes.IsEmpty());
    EXPECT_GT(outcome.value.meshes[0]->GetVertices().GetSize(), 0U);
}

TEST(GltfMeshoptTest, BindFromPathImportsMeshoptAsset) {
    const Afire::Utf8String path = MeshoptCubePath();
    if (!IsRegularFile(path.CStr())) {
        GTEST_SKIP() << "MeshoptCubeTest.gltf not available";
    }

#if !AFIRE_ENABLE_GLTF_MESHOPT
    GTEST_SKIP() << "AFIRE_ENABLE_GLTF_MESHOPT is disabled";
#endif

    Afire::GameWorld world{};
    Afire::GameObject* owner = world.CreateGameObject();
    ASSERT_NE(owner, nullptr);
    ASSERT_TRUE(Afire::GltfAssetBinder::BindFromPath(*owner, path.CStr()));
    EXPECT_FALSE(owner->GetChildren().IsEmpty());
}
