#include <gtest/gtest.h>

#include "spark/config.hpp"
#include "spark/render/gpu/VulkanSkinnedMeshCpuPack.hpp"
#include "spark/render/scene/VulkanSceneVertexLayout.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"

#include <cmath>
#include <sys/stat.h>

namespace {

bool IsRegularFile(const char* path) {
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

[[nodiscard]] float FirstVertexPositionL1(
        const Spark::Array<float>& interleaved,
        const Spark::Vector3& reference) {
    if (interleaved.GetSize() < 3U) {
        return 0.0F;
    }
    const float dx = interleaved[0] - reference.x;
    const float dy = interleaved[1] - reference.y;
    const float dz = interleaved[2] - reference.z;
    return std::fabs(dx) + std::fabs(dy) + std::fabs(dz);
}

void ExpectIndicesWithinVertexRange(
        const Spark::Array<std::uint32_t>& indices,
        const std::uint32_t vertexCount) {
    ASSERT_GT(vertexCount, 0U);
    for (std::size_t i = 0; i < indices.GetSize(); ++i) {
        EXPECT_LT(indices[i], vertexCount) << "index " << i;
    }
}

}  // namespace

TEST(SkinnedDualMeshCpuPackTest, BrainStemAndFoxProduceDistinctCpuPacks) {
    Spark::Utf8String brainPath(SPARK_ASSETS_DIR);
    brainPath.AppendUtf8("/models/BrainStem.glb");
    Spark::Utf8String foxPath(SPARK_ASSETS_DIR);
    foxPath.AppendUtf8("/models/Fox.glb");
    if (!IsRegularFile(brainPath.CStr()) || !IsRegularFile(foxPath.CStr())) {
        GTEST_SKIP() << "BrainStem.glb and/or Fox.glb not available";
    }

    Spark::GameWorld world{};
    const Spark::SkinnedGltfAsset brain = world.Assets().LoadSkinnedGltf(brainPath.CStr());
    const Spark::SkinnedGltfAsset fox = world.Assets().LoadSkinnedGltf(foxPath.CStr());
    ASSERT_TRUE(static_cast<bool>(brain.mesh));
    ASSERT_TRUE(static_cast<bool>(fox.mesh));
    ASSERT_NE(brain.mesh.Get(), fox.mesh.Get());

    Spark::Array<float> brainVerts{};
    Spark::Array<std::uint32_t> brainIndices{};
    Spark::Array<float> foxVerts{};
    Spark::Array<std::uint32_t> foxIndices{};
    Spark::PackSkinnedMeshCpu(*brain.mesh, brainVerts, brainIndices);
    Spark::PackSkinnedMeshCpu(*fox.mesh, foxVerts, foxIndices);
    ASSERT_FALSE(brainVerts.IsEmpty());
    ASSERT_FALSE(foxVerts.IsEmpty());
    ASSERT_FALSE(brainIndices.IsEmpty());
    ASSERT_FALSE(foxIndices.IsEmpty());

    const std::uint32_t brainVertexCount = static_cast<std::uint32_t>(
            brainVerts.GetSize() / Spark::VulkanSceneVertexLayout::kFloatsPerVertex);
    const std::uint32_t foxVertexCount = static_cast<std::uint32_t>(
            foxVerts.GetSize() / Spark::VulkanSceneVertexLayout::kFloatsPerVertex);
    EXPECT_NE(brainVertexCount, foxVertexCount);
    ExpectIndicesWithinVertexRange(brainIndices, brainVertexCount);
    ExpectIndicesWithinVertexRange(foxIndices, foxVertexCount);

    const Spark::Vector3 brainRef{brainVerts[0], brainVerts[1], brainVerts[2]};
    const float foxVsBrain = FirstVertexPositionL1(foxVerts, brainRef);
    EXPECT_GT(foxVsBrain, 1.0e-4F) << "packs should not share identical first-vertex positions";
}