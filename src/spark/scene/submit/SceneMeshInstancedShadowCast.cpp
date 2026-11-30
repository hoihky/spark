#include "spark/scene/submit/SceneMeshInstancedShadowCast.hpp"

#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"
#include "spark/scene/mesh/SceneMeshInstancedBatch.hpp"

namespace Spark {

namespace {

[[nodiscard]] bool DrawTemplateCastsShadow(const SceneDrawItem& d) noexcept {
    if (d.skyMode != SceneSkyMode::None) {
        return false;
    }
    if ((d.shadowFlags & kSceneShadowCast) == 0) {
        return false;
    }
    if (d.opacity < 0.999F || d.alphaBlend || d.gltfExtensions.transmissionFactor > 0.01F) {
        return false;
    }
    return d.mesh == SceneMeshSlot::UnitCube || d.mesh == SceneMeshSlot::GroundPlane ||
           (d.mesh == SceneMeshSlot::Custom && d.customMesh);
}

}  // namespace

bool SceneMeshInstancedBatchCastsDirectionalShadow(const SceneMeshInstancedBatch& batch) noexcept {
    if (batch.GetInstanceCount() == 0U) {
        return false;
    }
    return DrawTemplateCastsShadow(batch.GetDrawTemplate());
}

std::uint32_t CountMeshInstancedShadowCastBatches(const SceneRenderParams& params) noexcept {
    std::uint32_t count = 0;
    for (std::size_t i = 0; i < params.meshInstancedBatches.GetSize(); ++i) {
        if (SceneMeshInstancedBatchCastsDirectionalShadow(params.meshInstancedBatches[i])) {
            ++count;
        }
    }
    return count;
}

}  // namespace Spark