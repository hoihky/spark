#pragma once

#include "afire/core/Array.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/mesh/SkinnedMesh.hpp"

namespace Afire {

namespace VulkanRendererGpu {

/**
 * CPU-side interleaved vertex packing for the scene vertex format (keeps mesh layout out of buffer code).
 */
class VulkanGpuMeshInterleaved {
public:
    static void AppendRigidMeshVertexToInterleaved(const Mesh::Vertex& v, Array<float>& interleaved);
    static void AppendSkinnedVertexToInterleaved(const SkinnedMesh::Vertex& v, Array<float>& interleaved);
};

}  // namespace VulkanRendererGpu
}  // namespace Afire
