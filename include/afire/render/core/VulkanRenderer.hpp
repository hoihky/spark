#pragma once

#include "afire/core/Array.hpp"
#include "afire/engine/IFramePresenter.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/media/VideoRecordingSettings.hpp"

#include <vulkan/vulkan.h>

#include "afire/render/core/VulkanDeviceContext.hpp"
#include "afire/render/core/VulkanFrameCapture.hpp"
#include "afire/render/core/VulkanFrameSync.hpp"
#include "afire/render/scene/VulkanSceneDescriptors.hpp"
#include "afire/render/scene/VulkanClusteredForwardLights.hpp"
#include "afire/render/scene/SceneSkinSsboBatch.hpp"
#include "afire/render/scene/VulkanCustomMeshPool.hpp"
#include "afire/render/scene/VulkanDeferredUploadBatch.hpp"
#include "afire/render/present/VulkanDepthResources.hpp"
#include "afire/render/shadow/VulkanDirectionalShadowFrameState.hpp"
#include "afire/render/shadow/VulkanDirectionalShadowPass.hpp"
#include "afire/render/shadow/VulkanPunctualShadowFrameState.hpp"
#include "afire/render/shadow/VulkanPunctualShadowPass.hpp"
#include "afire/render/post/VulkanHdrTonemapPass.hpp"
#include "afire/render/post/VulkanScreenSpaceEffectsPass.hpp"
#include "afire/render/sprites2d/VulkanParticlePass.hpp"
#include "afire/render/present/VulkanPresentRenderPass.hpp"
#include "afire/render/present/VulkanPresentationFramebuffers.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/render/scene/VulkanSceneMeshGpu.hpp"
#include "afire/render/scene/VulkanSceneOpaqueBackground.hpp"
#include "afire/render/scene/VulkanOffscreenRenderTarget.hpp"
#include "afire/render/scene/VulkanRenderTargetRegistry.hpp"
#include "afire/render/scene/VulkanWaterPass.hpp"
#include "afire/render/scene/VulkanDecalPass.hpp"
#include "afire/render/scene/VulkanSceneOpaquePass.hpp"
#include "afire/render/scene/VulkanScenePipeline.hpp"
#include "afire/render/scene/VulkanSceneHdrTextureUploader.hpp"
#include "afire/render/scene/VulkanSceneTextureUploader.hpp"
#include "afire/render/scene/VulkanSceneUniformWriter.hpp"
#include "afire/render/ui/VulkanScreenUiPass.hpp"
#include "afire/render/gpu/VulkanSpvShaderLoader.hpp"
#include "afire/render/sprites2d/Vulkan2DCompositePass.hpp"
#include "afire/render/sprites2d/VulkanCompositeTonemapBlit.hpp"
#include "afire/render/sprites2d/VulkanScene2DCompositeCapture.hpp"
#include "afire/render/sprites2d/VulkanSpritePass.hpp"
#include "afire/render/sprites2d/VulkanTilemapPass.hpp"
#include "afire/render/foliage/VulkanFoliageInstancedPass.hpp"
#include "afire/render/platform/Window.hpp"

#include "afire/ui/imgui/IImGuiLayer.hpp"
#include "afire/ui/imgui/ImGuiLayerFactory.hpp"
#include "afire/ui/imgui/ImGuiLayerRegistry.hpp"
#include "afire/core/UniquePtr.hpp"

#include <cstddef>
#include <cstdint>

#include <chrono>

namespace Afire {

/**
 * Vulkan frame renderer: coordinates scene passes, presentation, and per-frame GPU uploads.
 * Instance, device, queues, and swapchain images live in <c>VulkanDeviceContext</c>.
 * Low-level Vulkan helpers live under <c>VulkanRendererGpu</c> (e.g. <c>VulkanGpuBufferImage</c>).
 * Presentation and sync are split into <c>VulkanDeviceContext</c>, <c>VulkanPresentationSwapchain</c>,
 * <c>VulkanPresentRenderPass</c>, <c>VulkanDepthResources</c>, <c>VulkanPresentationFramebuffers</c>,
 * <c>VulkanSceneDescriptors</c>, <c>VulkanFrameSync</c>, and <c>VulkanFrameCapture</c> so this class
 * orchestrates frame flow and scene data.
 * Rendering subsystems are composed (not inherited): `VulkanSpvShaderLoader`, `VulkanSceneUniformWriter`,
 * `VulkanScenePipeline`, `VulkanDeferredUploadBatch`, `VulkanDirectionalShadowPass`, `VulkanPunctualShadowPass`,
 * `VulkanHdrTonemapPass`, `VulkanScreenSpaceEffectsPass` (SSAO), `VulkanParticlePass`,
 * `VulkanTilemapPass`, `VulkanSpritePass`, and `VulkanScreenUiPass` own their respective render slices (`VulkanScreenUiClip`
 * supplies shared scissor helpers).
 */
class VulkanRenderer : public IFramePresenter {
public:
    explicit VulkanRenderer(Window& appWindow);
    VulkanRenderer(const VulkanRenderer&) = delete;
    VulkanRenderer& operator=(const VulkanRenderer&) = delete;
    VulkanRenderer(VulkanRenderer&&) = delete;
    VulkanRenderer& operator=(VulkanRenderer&&) = delete;
    ~VulkanRenderer();

    void PresentFrame() override;
    void NotifySwapchainResize() override;
    void SetSceneRenderParams(const SceneRenderParams& params) override;
    [[nodiscard]] bool TryGetMutableSceneRenderParams(SceneRenderParams*& outParams) noexcept override;
    void RequestScreenshotSave(const char* pathUtf8) override;
    [[nodiscard]] bool BeginVideoRecording(const VideoRecordingSettings& settings) override;
    void EndVideoRecording() override;
    [[nodiscard]] bool IsVideoRecording() const override;
    [[nodiscard]] VideoRecorder* GetActiveVideoRecorder() override;
    [[nodiscard]] bool TryGetDrawableSize(int& outWidth, int& outHeight) const override;
    [[nodiscard]] IRenderTargetService* TryGetRenderTargetService() noexcept override { return &renderTargetRegistry; }

    void DrawFrame();

    /** Dear ImGui integration (null object when <c>AFIRE_ENABLE_IMGUI</c> is off). */
    [[nodiscard]] IImGuiLayer& GetImGuiLayer() noexcept { return *imguiLayer; }
    [[nodiscard]] const IImGuiLayer& GetImGuiLayer() const noexcept { return *imguiLayer; }

private:
    void CreatePersistentSceneResources();
    void DestroyPersistentSceneResources();

    void RecreateSwapchain();
    void CleanupSwapchain();
    void CreateDepthResources();
    void DestroyDepthResources();
    void CreateRenderPass();
    void RecreateHdrFlightTargets();
    void CreateFramebuffers();
    void CreateCommandPool();
    void RecordSceneCommandBuffer(VkCommandBuffer commandBuffer, std::uint32_t imageIndex, std::uint32_t frameIndex);

    void CreateSceneGeometry();

    void WriteUniformBuffer(std::uint32_t frameIndex);

    void RecordShadowMapPass(VkCommandBuffer commandBuffer, std::uint32_t frameIndex);

    void InitImGuiBackend();
    void InvalidateImGuiBackend() noexcept;
    void ShutdownImGuiBackend() noexcept;
    void RecordImGuiDrawData(VkCommandBuffer commandBuffer);

    VulkanDeviceContext deviceContext;
    VulkanFrameSync frameSync;
    VulkanSceneDescriptors sceneDescriptors;
    VulkanSpvShaderLoader shaderLoader;
    VulkanSceneUniformWriter sceneUniformWriter;
    VulkanClusteredForwardLights clusteredForwardLights;
    VulkanFrameCapture frameCapture;
    VulkanDirectionalShadowPass directionalShadow;
    VulkanDirectionalShadowFrameState shadowFrameState{};
    VulkanPunctualShadowPass punctualShadow;
    VulkanPunctualShadowFrameState punctualShadowFrameState{};
    VulkanHdrTonemapPass hdrTonemapPass;
    VulkanOffscreenLdrRenderPass offscreenLdrRenderPass;
    VulkanSceneOpaqueBackground opaqueBackground;
    VulkanScreenSpaceEffectsPass screenSpaceEffectsPass;
    VulkanSceneOpaquePass sceneOpaquePass;
    VulkanWaterPass waterPass;
    VulkanSceneTextureUploader sceneTextureUploader;
    VulkanSceneHdrTextureUploader sceneHdrTextureUploader;
    VulkanCustomMeshPool customMeshPool;
    VulkanDeferredUploadBatch deferredUploadBatch;
    VulkanScreenUiPass screenUi;
    VulkanParticlePass particlePass;
    VulkanTilemapPass tilemapPass;
    VulkanSpritePass spritePass;
    VulkanFoliageInstancedPass foliagePass;
    VulkanDecalPass decalPass;
    Vulkan2DCompositePass composite2DPass;
    VulkanScene2DCompositeCapture scene2DCompositeCapture;
    VulkanCompositeTonemapBlit compositeTonemapBlit;
    VulkanRenderTargetRegistry renderTargetRegistry;

    VulkanPresentationSwapchain& presentSwapchain() noexcept { return deviceContext.GetSwapchain(); }
    [[nodiscard]] const VulkanPresentationSwapchain& presentSwapchain() const noexcept {
        return deviceContext.GetSwapchain();
    }
    [[nodiscard]] VkDevice device() const noexcept { return deviceContext.GetDevice(); }
    [[nodiscard]] VkPhysicalDevice physicalDevice() const noexcept { return deviceContext.GetPhysicalDevice(); }
    [[nodiscard]] VkQueue graphicsQueue() const noexcept { return deviceContext.GetGraphicsQueue(); }
    [[nodiscard]] VkQueue presentQueue() const noexcept { return deviceContext.GetPresentQueue(); }

    /** Tonemap + screen UI (swapchain color only). */
    VulkanPresentRenderPass presentRenderPass;
    VulkanScenePipeline scenePipeline;
    VulkanPresentationFramebuffers presentationFramebuffers;

    VkFormat sceneDepthFormat = VK_FORMAT_UNDEFINED;
    /** One depth buffer per in-flight frame (avoids GPU races with parallel swapchain images). */
    Array<VulkanDepthResources> sceneDepthResources;

    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;
    VkBuffer indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory indexBufferMemory = VK_NULL_HANDLE;

    std::uint32_t cubeIndexCount = 0;
    std::uint32_t planeIndexCount = 0;
    std::uint32_t planeFirstIndex = 0;
    std::uint32_t spriteQuadFirstIndex = 0;
    std::uint32_t spriteQuadIndexCount = 0;
    std::int32_t cubeVertexOffset = 0;
    std::int32_t planeVertexOffset = 0;

    Array<CustomMeshGpuSlice> customDrawPacked;
    Array<CustomMeshGpuSlice> customDrawPackedTransparent;
    Array<CustomMeshGpuSlice> customDrawPackedWater;
    SceneSkinSsboFrameState skinSsboFrameState{};
    std::uint64_t submittedFrameCounter = 0;

    VkCommandPool commandPool = VK_NULL_HANDLE;
    Array<VkCommandBuffer> commandBuffers;

    bool framebufferResized = false;
    SceneRenderParams pendingScene{};
    /** Accumulates scene texture bindings across frames so frustum culling does not drop GPU layers. */
    Array<SharedPtr<Texture2D>> mergedSceneTextures{};
    Array<SharedPtr<Texture2D>> mergedSceneHdrTextures{};
    bool sceneParamsValid = false;
    /** Cached after <c>SetSceneRenderParams</c> from profile + overrides. */
    ResolvedSceneLighting resolvedLighting{};

    std::chrono::steady_clock::time_point recordingWallStart{};
    bool recordingWallClockValid = false;

    Window* boundWindow = nullptr;
    UniquePtr<IImGuiLayer> imguiLayer{};
};

}  // namespace Afire
