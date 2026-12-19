#pragma once

#include "afire/render/lighting/SceneLightingResolver.hpp"
#include "afire/render/shadow/VulkanDirectionalShadowFrameState.hpp"
#include "afire/render/scene/VulkanSceneDescriptors.hpp"
#include "afire/render/scene/VulkanSceneUniformWriter.hpp"
#include "afire/render/scene/VulkanRenderTargetRegistry.hpp"
#include "afire/render/shadow/VulkanDirectionalShadowPass.hpp"
#include "afire/render/sprites2d/Vulkan2DCompositePass.hpp"
#include "afire/render/sprites2d/VulkanSpritePass.hpp"
#include "afire/render/sprites2d/VulkanTilemapPass.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>

namespace Afire {

struct SceneRenderParams;

/** Records orthographic 2D composite resubmits into <c>RenderTexture</c> targets (minimap, etc.). */
class VulkanScene2DCompositeCapture final {
public:
    /** Scene exposure written during ortho capture; HDR HUD blit uses the same value when tonemapping. */
    static constexpr float kCompositeCaptureExposure = 1.35F;

    struct RecordContext {
        const SceneRenderParams* scene = nullptr;
        bool sceneParamsValid = false;
        std::uint32_t frameIndex = 0;
        VkRenderPass hdrRenderPass = VK_NULL_HANDLE;
        VulkanRenderTargetRegistry* renderTargets = nullptr;
        VulkanSceneDescriptors* descriptors = nullptr;
        VulkanSceneUniformWriter* uniformWriter = nullptr;
        const ResolvedSceneLighting* lighting = nullptr;
        VulkanDirectionalShadowPass* directionalShadow = nullptr;
        VulkanDirectionalShadowFrameState* shadowFrameState = nullptr;
        VulkanTilemapPass* tilemapPass = nullptr;
        VulkanSpritePass* spritePass = nullptr;
        Vulkan2DCompositePass* compositePass = nullptr;
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkBuffer indexBuffer = VK_NULL_HANDLE;
        std::uint32_t quadFirstIndex = 0;
        std::uint32_t quadIndexCount = 0;
        VkExtent2D presentExtent{};
    };

    void Record(VkCommandBuffer commandBuffer, const RecordContext& ctx) const noexcept;
};

}  // namespace Afire
