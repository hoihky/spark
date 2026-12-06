#pragma once

#include "spark/core/Array.hpp"

#include <cstdint>

namespace Spark {

class SkinnedMesh;

/** CPU interleaved pack used by <c>VulkanCustomMeshPool</c> (testable without GPU). */
void PackSkinnedMeshCpu(
        const SkinnedMesh& mesh,
        Array<float>& interleaved,
        Array<std::uint32_t>& meshIndices);

}  // namespace Spark