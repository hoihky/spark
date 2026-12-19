#pragma once

#include "afire/config.hpp"

namespace Afire {

class IImGuiLayer;
class IImGuiVulkanBackend;

#if AFIRE_ENABLE_IMGUI
[[nodiscard]] IImGuiVulkanBackend* TryGetImGuiVulkanBackend(IImGuiLayer* layer) noexcept;
#endif

}  // namespace Afire
