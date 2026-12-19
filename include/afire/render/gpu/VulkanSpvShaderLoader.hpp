#pragma once

#include "afire/core/Array.hpp"

#include <vulkan/vulkan.h>

namespace Afire {

/** Loads SPIR-V from <c>AFIRE_SHADER_SPV_DIR</c> and creates <c>VkShaderModule</c> instances. */
class VulkanSpvShaderLoader {
public:
    void SetDevice(VkDevice inDevice) noexcept { device = inDevice; }

    [[nodiscard]] Array<char> ReadSpvFile(const char* filename) const;

    [[nodiscard]] VkShaderModule CreateShaderModule(const Array<char>& code) const;

private:
    VkDevice device = VK_NULL_HANDLE;
};

}  // namespace Afire
