#include "spark/render/gpu/VulkanSkinnedMeshCpuPack.hpp"

#include "spark/render/core/VulkanRendererGpu.hpp"
#include "spark/render/scene/VulkanSceneVertexLayout.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"

namespace Spark {

void PackSkinnedMeshCpu(
        const SkinnedMesh& mesh,
        Array<float>& interleaved,
        Array<std::uint32_t>& meshIndices) {
    interleaved.Clear();
    meshIndices.Clear();
    const auto& verts = mesh.GetVertices();
    const auto& inds = mesh.GetIndices();
    if (verts.IsEmpty() || inds.IsEmpty()) {
        return;
    }
    const std::uint32_t vBase =
            static_cast<std::uint32_t>(interleaved.GetSize() / VulkanSceneVertexLayout::kFloatsPerVertex);
    for (std::size_t vi = 0; vi < verts.GetSize(); ++vi) {
        VulkanRendererGpu::AppendSkinnedVertexToInterleaved(verts[vi], interleaved);
    }
    for (std::size_t ii = 0; ii < inds.GetSize(); ++ii) {
        meshIndices.PushBack(vBase + inds[ii]);
    }
}

}  // namespace Spark