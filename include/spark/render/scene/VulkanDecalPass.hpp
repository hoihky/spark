#pragma once

#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/gpu/VulkanSpvShaderLoader.hpp"
#include "spark/render/scene/VulkanSceneMeshDraw.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>

namespace Spark {

struct VulkanDecalRecordContext {
    const SceneRenderParams* scene = nullptr;
    bool sceneParamsValid = false;
    std::uint32_t frameIndex = 0;
    VkExtent2D extent{};
    VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
    SceneMeshDrawBindings meshBindings{};
};

/** Projected decal pass: depth reprojection + albedo/ORM-tinted blend over opaque HDR (bindings 13/14). */
class VulkanDecalPass {
public:
    void CreateGraphicsPipeline(
            VkDevice device,
            VkRenderPass hdrRenderPass,
            VkDescriptorSetLayout sceneDescriptorSetLayout,
            const VulkanSpvShaderLoader& shaders);
    void DestroyGraphicsPipeline(VkDevice device);

    void Record(VkCommandBuffer commandBuffer, const VulkanDecalRecordContext& ctx) const;

private:
    struct DecalPushConstants {
        float model[16]{};
        float projectorWorldInv[16]{};
        float halfExtentsOpacity[4]{};
        std::int32_t textureLayer = -1;
    };

    static_assert(sizeof(DecalPushConstants) <= 256);

    VkShaderModule vertModule = VK_NULL_HANDLE;
    VkShaderModule fragModule = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
};

}  // namespace Spark