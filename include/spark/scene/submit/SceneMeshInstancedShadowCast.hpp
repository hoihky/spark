#pragma once

#include <cstdint>

namespace Spark {

class SceneMeshInstancedBatch;
struct SceneRenderParams;

/** True when this batch should participate in directional/punctual depth shadow passes. */
[[nodiscard]] bool SceneMeshInstancedBatchCastsDirectionalShadow(const SceneMeshInstancedBatch& batch) noexcept;

/** Count batches in <c>params</c> that would cast instanced shadows (CPU submit validation). */
[[nodiscard]] std::uint32_t CountMeshInstancedShadowCastBatches(const SceneRenderParams& params) noexcept;

}  // namespace Spark