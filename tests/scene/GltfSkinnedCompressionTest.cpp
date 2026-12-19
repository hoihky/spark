#include <gtest/gtest.h>

#include "afire/config.hpp"
#include "afire/scene/assets/gltf/GltfPrimitiveDecoder.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

}  // namespace

TEST(GltfSkinnedCompressionTest, FoxSkinnedMeshStillLoads) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.mesh));
    EXPECT_GT(asset.mesh->GetVertices().GetSize(), 0U);
    EXPECT_TRUE(static_cast<bool>(asset.skeleton));
    EXPECT_GT(asset.skeleton->GetJointCount(), 0U);
}

TEST(GltfSkinnedCompressionTest, DecoderRegistryReadsSkinnedAttributes) {
    Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "Fox.glb not available";
    }

    Afire::GameWorld world{};
    const Afire::SkinnedGltfAsset asset = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    ASSERT_TRUE(static_cast<bool>(asset.mesh));
    const Afire::SkinnedMesh::Vertex& vertex = asset.mesh->GetVertices()[0];
    const float weightSum = vertex.weights[0] + vertex.weights[1] + vertex.weights[2] + vertex.weights[3];
    EXPECT_GT(weightSum, 0.99F);
    EXPECT_LT(weightSum, 1.01F);
}
