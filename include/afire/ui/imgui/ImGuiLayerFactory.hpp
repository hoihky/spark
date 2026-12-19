#pragma once

#include "afire/core/UniquePtr.hpp"

namespace Afire {

class IImGuiLayer;

/** Factory (creational pattern): returns a Vulkan-backed layer or a no-op null layer. */
[[nodiscard]] UniquePtr<IImGuiLayer> CreateImGuiLayer();

}  // namespace Afire
