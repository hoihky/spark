#pragma once

#include <cstdint>
#include <limits>

namespace Spark {

class SkinnedMesh;

/** Packed draw slice for custom rigid/skinned meshes in GPU vertex/index buffers. */
struct CustomMeshGpuSlice {
    std::uint32_t firstIndex = 0;
    std::uint32_t indexCount = 0;
    std::int32_t vertexOffset = 0;
    /** When set, draw uses <c>VulkanCustomMeshPool</c> per-mesh buffers instead of the combined custom pool. */
    const SkinnedMesh* skinnedMeshBinding = nullptr;
    /** Index into <c>VulkanCustomMeshPool</c> skinned pack list; authoritative with <c>skinnedMeshBinding</c>. */
    std::uint32_t skinnedPackIndex = std::numeric_limits<std::uint32_t>::max();
};

}  // namespace Spark
