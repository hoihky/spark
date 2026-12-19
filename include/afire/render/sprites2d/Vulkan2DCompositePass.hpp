#pragma once

#include "afire/render/sprites2d/VulkanSpritePass.hpp"
#include "afire/render/sprites2d/VulkanTilemapPass.hpp"

#include <vulkan/vulkan.h>

namespace Afire {

/**
 * Records tilemaps and sprites in correct compositing order: blend pass first
 * (multiply → opaque → alpha → screen → additive), then sorting layer and <c>sortOrder</c>.
 */
class Vulkan2DCompositePass {
public:
    void Record(
            VkCommandBuffer commandBuffer,
            const VulkanTilemapPass& tilemapPass,
            VulkanSpritePass& spritePass,
            const VulkanTilemapRecordContext& tilemapCtx,
            const VulkanSpriteRecordContext& spriteCtx) const;
};

}  // namespace Afire
