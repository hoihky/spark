#pragma once

#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/render/shadow/VulkanDirectionalShadowFrameState.hpp"
#include "afire/render/shadow/VulkanDirectionalShadowPass.hpp"

#include <vulkan/vulkan.h>

namespace Afire {

/** Packs scene uniform buffer (std140) and directional shadow cascade state for the current frame. */
class VulkanSceneUniformWriter {
public:
    void Write(
            void* mappedUbo,
            const SceneRenderParams& scene,
            const ResolvedSceneLighting& lighting,
            VkExtent2D swapchainExtent,
            const VulkanDirectionalShadowPass& shadowPass,
            std::uint32_t frameIndex,
            VulkanDirectionalShadowFrameState& shadowOut) const;
};

}  // namespace Afire
