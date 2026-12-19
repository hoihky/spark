#pragma once

#include "afire/core/Array.hpp"

#include <cstdint>
#include <vulkan/vulkan.h>

namespace Afire {

/**
 * Swapchain color images and views (no framebuffers — those depend on render pass + depth).
 */
class VulkanPresentationSwapchain {
public:
    VkSwapchainKHR khr = VK_NULL_HANDLE;
    Array<VkImage> images;
    Array<VkImageView> imageViews;
    VkFormat imageFormat{};
    VkExtent2D extent{};

    void Destroy(VkDevice device) noexcept;
};

}  // namespace Afire
