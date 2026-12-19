#pragma once

#include "afire/core/Array.hpp"

#include <cstdint>

namespace Afire {

class SkinnedMesh;

/** CPU interleaved pack used by <c>VulkanCustomMeshPool</c> (testable without GPU). */
void PackSkinnedMeshCpu(
        const SkinnedMesh& mesh,
        Array<float>& interleaved,
        Array<std::uint32_t>& meshIndices);

}  // namespace Afire