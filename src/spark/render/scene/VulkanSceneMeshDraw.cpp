#include "spark/render/scene/VulkanSceneMeshDraw.hpp"

#include "spark/render/scene/VulkanCustomMeshPool.hpp"

namespace Spark {

SceneMeshDrawRange ResolveSceneMeshDrawRange(
        const SceneDrawItem& draw,
        const std::size_t drawIndex,
        const SceneMeshDrawBindings& bindings) noexcept {
    SceneMeshDrawRange out{};
    if (draw.mesh == SceneMeshSlot::UnitCube || draw.mesh == SceneMeshSlot::GroundPlane) {
        out.binding = SceneMeshGeometryBinding::StaticScene;
        switch (draw.mesh) {
        case SceneMeshSlot::UnitCube:
            out.indexCount = bindings.cubeIndexCount;
            out.firstIndex = 0;
            out.vertexOffset = bindings.cubeVertexOffset;
            break;
        case SceneMeshSlot::GroundPlane:
            out.indexCount = bindings.planeIndexCount;
            out.firstIndex = bindings.planeFirstIndex;
            out.vertexOffset = bindings.planeVertexOffset;
            break;
        case SceneMeshSlot::Custom:
        default:
            return out;
        }
        out.drawable = out.indexCount > 0 && bindings.staticVertexBuffer != VK_NULL_HANDLE &&
                       bindings.staticIndexBuffer != VK_NULL_HANDLE;
        return out;
    }

    if (draw.mesh != SceneMeshSlot::Custom) {
        return out;
    }
    if (bindings.customDrawPacked == nullptr || drawIndex >= bindings.customDrawPacked->GetSize()) {
        return out;
    }
    const CustomMeshGpuSlice& pk = (*bindings.customDrawPacked)[drawIndex];
    if (pk.indexCount == 0) {
        return out;
    }
    if (pk.skinnedMeshBinding != nullptr && bindings.customMeshPool != nullptr) {
        const VulkanCustomMeshPool::SkinnedMeshBindings skinnedBindings =
                bindings.customMeshPool->TryGetSkinnedMeshBindings(pk.skinnedMeshBinding);
        if (skinnedBindings.vertexBuffer == VK_NULL_HANDLE ||
            skinnedBindings.indexBuffer == VK_NULL_HANDLE) {
            return out;
        }
        out.customVertexBufferOverride = skinnedBindings.vertexBuffer;
        out.customIndexBufferOverride = skinnedBindings.indexBuffer;
    } else if (bindings.customVertexBuffer == VK_NULL_HANDLE || bindings.customIndexBuffer == VK_NULL_HANDLE) {
        return out;
    }
    out.binding = SceneMeshGeometryBinding::CustomDynamic;
    out.indexCount = pk.indexCount;
    out.firstIndex = pk.firstIndex;
    out.vertexOffset = pk.vertexOffset;
    out.drawable = true;
    return out;
}

void BindSceneMeshBuffersForDraw(
        const VkCommandBuffer commandBuffer,
        const SceneMeshDrawRange& range,
        const SceneMeshDrawBindings& bindings,
        SceneMeshBindState& state,
        const VkDeviceSize vertexBindingOffset) noexcept {
    if (range.binding == SceneMeshGeometryBinding::StaticScene) {
        if (state.bound != SceneMeshGeometryBinding::StaticScene) {
            vkCmdBindVertexBuffers(commandBuffer, 0, 1, &bindings.staticVertexBuffer, &vertexBindingOffset);
            vkCmdBindIndexBuffer(commandBuffer, bindings.staticIndexBuffer, 0, VK_INDEX_TYPE_UINT32);
            state.bound = SceneMeshGeometryBinding::StaticScene;
            state.lastCustomVertex = VK_NULL_HANDLE;
            state.lastCustomIndex = VK_NULL_HANDLE;
        }
        return;
    }
    if (range.binding != SceneMeshGeometryBinding::CustomDynamic) {
        return;
    }
    if (state.bound != SceneMeshGeometryBinding::CustomDynamic) {
        state.bound = SceneMeshGeometryBinding::CustomDynamic;
        state.lastCustomVertex = VK_NULL_HANDLE;
        state.lastCustomIndex = VK_NULL_HANDLE;
    }
    VkBuffer customVertex = range.customVertexBufferOverride != VK_NULL_HANDLE
                                  ? range.customVertexBufferOverride
                                  : bindings.customVertexBuffer;
    VkBuffer customIndex = range.customIndexBufferOverride != VK_NULL_HANDLE
                                   ? range.customIndexBufferOverride
                                   : bindings.customIndexBuffer;
    if (customVertex == VK_NULL_HANDLE || customIndex == VK_NULL_HANDLE) {
        return;
    }
    if (state.lastCustomVertex != customVertex || state.lastCustomIndex != customIndex) {
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, &customVertex, &vertexBindingOffset);
        vkCmdBindIndexBuffer(commandBuffer, customIndex, 0, VK_INDEX_TYPE_UINT32);
        state.lastCustomVertex = customVertex;
        state.lastCustomIndex = customIndex;
    }
}

}  // namespace Spark
