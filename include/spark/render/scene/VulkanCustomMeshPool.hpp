#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/HashMap.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/render/scene/VulkanSceneMeshGpu.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>

namespace Spark {

class Mesh;
class SkinnedMesh;

/**
 * Dynamic custom rigid/skinned mesh geometry: CPU pack, async GPU upload via command buffer copies,
 * deferred buffer retirement (no vkDeviceWaitIdle on rebuild).
 */
class VulkanCustomMeshPool {
public:
    struct Bindings {
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkBuffer indexBuffer = VK_NULL_HANDLE;
    };

    void CreateResources(VkPhysicalDevice physicalDevice, VkDevice device);
    void DestroyResources(VkDevice device);

    /** Call after the in-flight fence for the current frame slot has been waited on. */
    void ReleaseRetiredBuffers(std::uint64_t frameCounter);

    /**
     * Rebuild CPU geometry when the scene fingerprint changes; memcpy into host staging.
     * Device buffer (re)allocation retires the previous set without blocking the GPU.
     */
    void UpdateFromScene(
            const SceneRenderParams& scene,
            std::uint64_t frameCounter,
            std::uint32_t maxFramesInFlight);

    /** Records staging→device copies + vertex/index barriers before custom mesh draws. */
    void RecordUploads(VkCommandBuffer commandBuffer);

    /** Drop cached mesh pointers (e.g. when leaving a 3D demo so stale CPU meshes are not repacked). */
    void ClearKnownMeshes() noexcept;

    [[nodiscard]] Bindings GetBindings() const noexcept;
    void FillCustomDrawPacked(
            const SceneRenderParams& scene,
            Array<CustomMeshGpuSlice>& outOpaquePacked,
            Array<CustomMeshGpuSlice>& outTransparentPacked,
            Array<CustomMeshGpuSlice>& outWaterPacked) const;

    [[nodiscard]] CustomMeshGpuSlice TryGetRigidMeshSlice(const Mesh* mesh) const noexcept;
    /** Resolve index range + pack binding for one skinned draw (call after GPU uploads). */
    [[nodiscard]] CustomMeshGpuSlice TryResolveSkinnedDrawSlice(const SceneDrawItem& draw) const noexcept;

    struct SkinnedMeshBindings {
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkBuffer indexBuffer = VK_NULL_HANDLE;
    };
    [[nodiscard]] SkinnedMeshBindings TryGetSkinnedMeshBindings(const SkinnedMesh* mesh) const noexcept;
    [[nodiscard]] SkinnedMeshBindings TryGetSkinnedMeshBindingsByPackIndex(
            std::uint32_t packIndex,
            const SkinnedMesh* expectedMesh) const noexcept;
    /** Max joint index in mesh weights + 1; 0 when unknown. Used to reject undersized GPU palettes. */
    [[nodiscard]] std::uint32_t TryGetSkinnedMeshRequiredJointCount(const SkinnedMesh* mesh) const noexcept;

private:
    struct BufferSet {
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
        VkBuffer indexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory indexMemory = VK_NULL_HANDLE;
        VkDeviceSize vertexCapacityBytes = 0;
        VkDeviceSize indexCapacityBytes = 0;
    };

    struct PackUploadStaging {
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
        void* vertexMapped = nullptr;
        VkDeviceSize vertexBytes = 0;
        VkBuffer indexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory indexMemory = VK_NULL_HANDLE;
        void* indexMapped = nullptr;
        VkDeviceSize indexBytes = 0;
    };

    struct SkinnedMeshGpuPack {
        BufferSet buffers{};
        PackUploadStaging uploadStaging{};
        Array<float> cpuInterleaved;
        Array<std::uint32_t> cpuIndices;
        std::uint64_t fingerprint = 0;
        std::uint32_t sourceVertexCount = 0;
        std::uint32_t sourceIndexCount = 0;
        std::uint32_t maxInfluenceJointIndex = 0;
        bool uploadPending = false;
        /** True after a successful staging→device copy for the current device buffers. */
        bool gpuGeometryReady = false;
    };

    struct RetiredSet {
        BufferSet buffers{};
        std::uint64_t safeAfterFrame = 0;
    };

    void DestroyBufferSet(BufferSet& set, VkDevice device);
    void DestroyPackUploadStaging(PackUploadStaging& staging, VkDevice device) noexcept;
    void EnsurePackUploadStaging(PackUploadStaging& staging, VkDeviceSize vertexBytes, VkDeviceSize indexBytes);
    void QueueRetire(BufferSet&& set, std::uint64_t safeAfterFrame);
    void EnsureStagingCapacity(VkDeviceSize vertexBytes, VkDeviceSize indexBytes);
    bool EnsureDeviceCapacity(
            VkDeviceSize vertexBytes,
            VkDeviceSize indexBytes,
            std::uint64_t frameCounter,
            std::uint32_t maxFramesInFlight);
    [[nodiscard]] std::uint64_t ComputeFingerprint(const SceneRenderParams& scene) const;
    void RegisterMeshesFromDraws(const SceneRenderParams& scene);
    [[nodiscard]] std::uint64_t ComputeRigidFingerprint() const;
    void PackRigidKnownGeometry(Array<float>& interleaved, Array<std::uint32_t>& indices);
    void UpdateSkinnedMeshPacks(const std::uint64_t frameCounter, const std::uint32_t maxFramesInFlight);
    void RemoveStaleSkinnedMeshPacks(const std::uint64_t frameCounter, const std::uint32_t maxFramesInFlight);
    void DestroySkinnedMeshPacks(VkDevice device) noexcept;
    void RecordSkinnedMeshUploads(const VkCommandBuffer commandBuffer);
    [[nodiscard]] CustomMeshGpuSlice ResolveRigidDrawSlice(const SceneDrawItem& draw) const;
    [[nodiscard]] CustomMeshGpuSlice ResolveSkinnedDrawSlice(const SceneDrawItem& draw) const;  // internal alias
    [[nodiscard]] static bool PackCpuMatchesMesh(const SkinnedMeshGpuPack& pack, const SkinnedMesh* mesh) noexcept;
    [[nodiscard]] SkinnedMeshGpuPack* FindSkinnedPackMutable(const SkinnedMesh* mesh) noexcept;
    [[nodiscard]] const SkinnedMeshGpuPack* FindSkinnedPack(const SkinnedMesh* mesh) const noexcept;

    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;

    BufferSet active{};
    Array<RetiredSet> retired{};

    VkBuffer stagingVertex = VK_NULL_HANDLE;
    VkDeviceMemory stagingVertexMemory = VK_NULL_HANDLE;
    void* stagingVertexMapped = nullptr;
    VkDeviceSize stagingVertexCapacity = 0;

    VkBuffer stagingIndex = VK_NULL_HANDLE;
    VkDeviceMemory stagingIndexMemory = VK_NULL_HANDLE;
    void* stagingIndexMapped = nullptr;
    VkDeviceSize stagingIndexCapacity = 0;

    VkDeviceSize pendingVertexBytes = 0;
    VkDeviceSize pendingIndexBytes = 0;
    bool uploadPending = false;
    Array<float> rigidCpuInterleaved{};
    Array<std::uint32_t> rigidCpuIndices{};
    VkDeviceSize lastSkinnedStagingVertexBytes = 0;
    VkDeviceSize lastSkinnedStagingIndexBytes = 0;

    std::uint64_t lastFingerprint = 0;
    Array<const Mesh*> knownRigidMeshes{};
    Array<const SkinnedMesh*> knownSkinnedMeshes{};
    HashMap<const Mesh*, CustomMeshGpuSlice> rigidSlices{};
    Array<const SkinnedMesh*> skinnedMeshPackKeys{};
    Array<SkinnedMeshGpuPack> skinnedMeshPacks{};
};

}  // namespace Spark
