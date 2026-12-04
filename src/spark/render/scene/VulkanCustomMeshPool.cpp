#include "spark/render/scene/VulkanCustomMeshPool.hpp"

#include "spark/core/ContentFingerprint.hpp"
#include "spark/render/core/VulkanRendererGpu.hpp"
#include "spark/render/scene/VulkanSceneVertexLayout.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/scene/mesh/MeshSubmesh.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"
#include "spark/math/Vector3.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace Spark {

namespace {

void DestroyStagingBuffer(
        VkDevice device,
        VkBuffer& buffer,
        VkDeviceMemory& memory,
        void*& mapped) {
    if (device == VK_NULL_HANDLE) {
        return;
    }
    if (mapped != nullptr) {
        vkUnmapMemory(device, memory);
        mapped = nullptr;
    }
    if (buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(device, buffer, nullptr);
        buffer = VK_NULL_HANDLE;
    }
    if (memory != VK_NULL_HANDLE) {
        vkFreeMemory(device, memory, nullptr);
        memory = VK_NULL_HANDLE;
    }
}

}  // namespace

void VulkanCustomMeshPool::DestroyBufferSet(BufferSet& set, VkDevice device) {
    if (device == VK_NULL_HANDLE) {
        return;
    }
    if (set.vertexBuffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(device, set.vertexBuffer, nullptr);
        set.vertexBuffer = VK_NULL_HANDLE;
    }
    if (set.vertexMemory != VK_NULL_HANDLE) {
        vkFreeMemory(device, set.vertexMemory, nullptr);
        set.vertexMemory = VK_NULL_HANDLE;
    }
    if (set.indexBuffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(device, set.indexBuffer, nullptr);
        set.indexBuffer = VK_NULL_HANDLE;
    }
    if (set.indexMemory != VK_NULL_HANDLE) {
        vkFreeMemory(device, set.indexMemory, nullptr);
        set.indexMemory = VK_NULL_HANDLE;
    }
    set.vertexCapacityBytes = 0;
    set.indexCapacityBytes = 0;
}

void VulkanCustomMeshPool::DestroyPackUploadStaging(PackUploadStaging& staging, const VkDevice device) noexcept {
    DestroyStagingBuffer(device, staging.vertexBuffer, staging.vertexMemory, staging.vertexMapped);
    DestroyStagingBuffer(device, staging.indexBuffer, staging.indexMemory, staging.indexMapped);
    staging.vertexBytes = 0;
    staging.indexBytes = 0;
}

void VulkanCustomMeshPool::EnsurePackUploadStaging(
        PackUploadStaging& staging,
        const VkDeviceSize vertexBytes,
        const VkDeviceSize indexBytes) {
    if (device == VK_NULL_HANDLE) {
        return;
    }
    if (vertexBytes > staging.vertexBytes) {
        DestroyStagingBuffer(device, staging.vertexBuffer, staging.vertexMemory, staging.vertexMapped);
        staging.vertexBytes = vertexBytes;
        VulkanRendererGpu::CreateBuffer(
                physicalDevice,
                device,
                staging.vertexBytes,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                staging.vertexBuffer,
                staging.vertexMemory);
        if (vkMapMemory(device, staging.vertexMemory, 0, staging.vertexBytes, 0, &staging.vertexMapped) !=
                VK_SUCCESS) {
            throw std::runtime_error("VulkanCustomMeshPool: map per-pack staging vertex failed");
        }
    }
    if (indexBytes > staging.indexBytes) {
        DestroyStagingBuffer(device, staging.indexBuffer, staging.indexMemory, staging.indexMapped);
        staging.indexBytes = indexBytes;
        VulkanRendererGpu::CreateBuffer(
                physicalDevice,
                device,
                staging.indexBytes,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                staging.indexBuffer,
                staging.indexMemory);
        if (vkMapMemory(device, staging.indexMemory, 0, staging.indexBytes, 0, &staging.indexMapped) !=
                VK_SUCCESS) {
            throw std::runtime_error("VulkanCustomMeshPool: map per-pack staging index failed");
        }
    }
}

void VulkanCustomMeshPool::QueueRetire(BufferSet&& set, const std::uint64_t safeAfterFrame) {
    if (set.vertexBuffer == VK_NULL_HANDLE && set.indexBuffer == VK_NULL_HANDLE) {
        return;
    }
    RetiredSet entry{};
    entry.buffers = set;
    entry.safeAfterFrame = safeAfterFrame;
    retired.PushBack(entry);
    set = {};
}

void VulkanCustomMeshPool::CreateResources(const VkPhysicalDevice physicalDevice, const VkDevice device) {
    DestroyResources(device);
    this->physicalDevice = physicalDevice;
    this->device = device;
}

void VulkanCustomMeshPool::DestroyResources(const VkDevice device) {
    if (device == VK_NULL_HANDLE) {
        return;
    }
    for (std::size_t i = 0; i < retired.GetSize(); ++i) {
        DestroyBufferSet(retired[i].buffers, device);
    }
    retired.Clear();
    DestroyBufferSet(active, device);
    DestroyStagingBuffer(device, stagingVertex, stagingVertexMemory, stagingVertexMapped);
    DestroyStagingBuffer(device, stagingIndex, stagingIndexMemory, stagingIndexMapped);
    stagingVertexCapacity = 0;
    stagingIndexCapacity = 0;
    pendingVertexBytes = 0;
    pendingIndexBytes = 0;
    uploadPending = false;
    lastFingerprint = 0;
    rigidSlices.Clear();
    DestroySkinnedMeshPacks(device);
    knownRigidMeshes.Clear();
    knownSkinnedMeshes.Clear();
    physicalDevice = VK_NULL_HANDLE;
    this->device = VK_NULL_HANDLE;
}

void VulkanCustomMeshPool::ReleaseRetiredBuffers(const std::uint64_t frameCounter) {
    if (device == VK_NULL_HANDLE) {
        return;
    }
    std::size_t write = 0;
    for (std::size_t i = 0; i < retired.GetSize(); ++i) {
        if (retired[i].safeAfterFrame <= frameCounter) {
            DestroyBufferSet(retired[i].buffers, device);
        } else {
            if (write != i) {
                retired[write] = retired[i];
            }
            ++write;
        }
    }
    retired.Resize(write);
}

void VulkanCustomMeshPool::EnsureStagingCapacity(const VkDeviceSize vertexBytes, const VkDeviceSize indexBytes) {
    if (device == VK_NULL_HANDLE) {
        return;
    }
    if (vertexBytes > stagingVertexCapacity) {
        DestroyStagingBuffer(device, stagingVertex, stagingVertexMemory, stagingVertexMapped);
        stagingVertexCapacity = vertexBytes;
        VulkanRendererGpu::CreateBuffer(
                physicalDevice,
                device,
                stagingVertexCapacity,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                stagingVertex,
                stagingVertexMemory);
        if (vkMapMemory(device, stagingVertexMemory, 0, stagingVertexCapacity, 0, &stagingVertexMapped) !=
                VK_SUCCESS) {
            throw std::runtime_error("VulkanCustomMeshPool: map staging vertex failed");
        }
    }
    if (indexBytes > stagingIndexCapacity) {
        DestroyStagingBuffer(device, stagingIndex, stagingIndexMemory, stagingIndexMapped);
        stagingIndexCapacity = indexBytes;
        VulkanRendererGpu::CreateBuffer(
                physicalDevice,
                device,
                stagingIndexCapacity,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                stagingIndex,
                stagingIndexMemory);
        if (vkMapMemory(device, stagingIndexMemory, 0, stagingIndexCapacity, 0, &stagingIndexMapped) !=
                VK_SUCCESS) {
            throw std::runtime_error("VulkanCustomMeshPool: map staging index failed");
        }
    }
}

bool VulkanCustomMeshPool::EnsureDeviceCapacity(
        const VkDeviceSize vertexBytes,
        const VkDeviceSize indexBytes,
        const std::uint64_t frameCounter,
        const std::uint32_t maxFramesInFlight) {
    if (active.vertexBuffer != VK_NULL_HANDLE && active.indexBuffer != VK_NULL_HANDLE &&
        vertexBytes <= active.vertexCapacityBytes && indexBytes <= active.indexCapacityBytes) {
        return true;
    }

    if (active.vertexBuffer != VK_NULL_HANDLE || active.indexBuffer != VK_NULL_HANDLE) {
        QueueRetire(MoveTemp(active), frameCounter + static_cast<std::uint64_t>(maxFramesInFlight));
    }

    const VkDeviceSize vbAlloc = std::max(vertexBytes, active.vertexCapacityBytes);
    const VkDeviceSize ibAlloc = std::max(indexBytes, active.indexCapacityBytes);
    VulkanRendererGpu::CreateBuffer(
            physicalDevice,
            device,
            vbAlloc,
            VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            active.vertexBuffer,
            active.vertexMemory);
    VulkanRendererGpu::CreateBuffer(
            physicalDevice,
            device,
            ibAlloc,
            VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            active.indexBuffer,
            active.indexMemory);
    active.vertexCapacityBytes = vbAlloc;
    active.indexCapacityBytes = ibAlloc;
    return true;
}

std::uint64_t VulkanCustomMeshPool::ComputeFingerprint(const SceneRenderParams& /*scene*/) const {
    return ComputeRigidFingerprint();
}

void VulkanCustomMeshPool::RegisterMeshesFromDraws(const SceneRenderParams& scene) {
    auto isCustomDraw = [](const SceneDrawItem& d) noexcept {
        return d.mesh == SceneMeshSlot::Custom && (d.customMesh || d.skinnedMesh);
    };
    bool hasCustomDraw = false;
    for (std::size_t i = 0; i < scene.draws.GetSize(); ++i) {
        if (isCustomDraw(scene.draws[i])) {
            hasCustomDraw = true;
            break;
        }
    }
    if (!hasCustomDraw) {
        for (std::size_t i = 0; i < scene.transparentDraws.GetSize(); ++i) {
            if (isCustomDraw(scene.transparentDraws[i])) {
                hasCustomDraw = true;
                break;
            }
        }
    }
    if (!hasCustomDraw) {
        for (std::size_t i = 0; i < scene.waterDraws.GetSize(); ++i) {
            if (isCustomDraw(scene.waterDraws[i].item)) {
                hasCustomDraw = true;
                break;
            }
        }
    }
    if (!hasCustomDraw) {
        for (std::size_t i = 0; i < scene.foliageBatches.GetSize(); ++i) {
            if (scene.foliageBatches[i].GetSourceMesh()) {
                hasCustomDraw = true;
                break;
            }
        }
    }
    if (!hasCustomDraw) {
        for (std::size_t i = 0; i < scene.meshInstancedBatches.GetSize(); ++i) {
            if (scene.meshInstancedBatches[i].GetDrawTemplate().customMesh) {
                hasCustomDraw = true;
                break;
            }
        }
    }
    if (!hasCustomDraw) {
        ClearKnownMeshes();
        return;
    }

    // Rebuild from the current submission only. Accumulating raw pointers across frames
    // leaves dangling entries when SceneDrawItem SharedPtrs are released each frame.
    knownRigidMeshes.Clear();
    knownSkinnedMeshes.Clear();

    auto tryAddRigid = [this](const Mesh* mesh) {
        if (mesh == nullptr) {
            return;
        }
        for (std::size_t i = 0; i < knownRigidMeshes.GetSize(); ++i) {
            if (knownRigidMeshes[i] == mesh) {
                return;
            }
        }
        knownRigidMeshes.PushBack(mesh);
    };
    auto tryAddSkinned = [this](const SkinnedMesh* mesh) {
        if (mesh == nullptr) {
            return;
        }
        for (std::size_t i = 0; i < knownSkinnedMeshes.GetSize(); ++i) {
            if (knownSkinnedMeshes[i] == mesh) {
                return;
            }
        }
        knownSkinnedMeshes.PushBack(mesh);
    };
    auto ingest = [&](const SceneDrawItem& d) {
        if (d.mesh != SceneMeshSlot::Custom) {
            return;
        }
        if (d.skinnedMesh) {
            tryAddSkinned(d.skinnedMesh.Get());
            return;
        }
        if (d.customMesh) {
            tryAddRigid(d.customMesh.Get());
        }
    };
    for (std::size_t i = 0; i < scene.draws.GetSize(); ++i) {
        ingest(scene.draws[i]);
    }
    for (std::size_t i = 0; i < scene.transparentDraws.GetSize(); ++i) {
        ingest(scene.transparentDraws[i]);
    }
    for (std::size_t i = 0; i < scene.waterDraws.GetSize(); ++i) {
        ingest(scene.waterDraws[i].item);
    }
    for (std::size_t i = 0; i < scene.foliageBatches.GetSize(); ++i) {
        const SharedPtr<Mesh>& foliageMesh = scene.foliageBatches[i].GetSourceMesh();
        if (foliageMesh) {
            tryAddRigid(foliageMesh.Get());
        }
    }
    for (std::size_t i = 0; i < scene.meshInstancedBatches.GetSize(); ++i) {
        ingest(scene.meshInstancedBatches[i].GetDrawTemplate());
    }
}

CustomMeshGpuSlice VulkanCustomMeshPool::TryGetRigidMeshSlice(const Mesh* mesh) const noexcept {
    if (mesh == nullptr) {
        return CustomMeshGpuSlice{};
    }
    const CustomMeshGpuSlice* base = rigidSlices.Find(mesh);
    if (base == nullptr) {
        return CustomMeshGpuSlice{};
    }
    return *base;
}

namespace {

template<typename T>
void StableSortPointersByAddress(Array<const T*>& pointers) {
    const std::size_t n = pointers.GetSize();
    for (std::size_t i = 1; i < n; ++i) {
        const T* key = pointers[i];
        const std::uintptr_t keyAddr = reinterpret_cast<std::uintptr_t>(key);
        std::size_t j = i;
        while (j > 0 &&
               reinterpret_cast<std::uintptr_t>(pointers[j - 1]) > keyAddr) {
            pointers[j] = pointers[j - 1];
            --j;
        }
        pointers[j] = key;
    }
}

}  // namespace

std::uint64_t VulkanCustomMeshPool::ComputeRigidFingerprint() const {
    std::uint64_t h = Fnv64Begin();
    auto mixMesh = [&](const Mesh* p) {
        Fnv64Mix(h, reinterpret_cast<std::uintptr_t>(p));
        if (p != nullptr) {
            Fnv64Mix(h, static_cast<std::uint64_t>(p->GetVertices().GetSize()));
            Fnv64Mix(h, static_cast<std::uint64_t>(p->GetIndices().GetSize()));
            Fnv64Mix(h, static_cast<std::uint64_t>(p->GetGeometryRevision()));
        }
    };
    Array<const Mesh*> rigidCopy = knownRigidMeshes;
    StableSortPointersByAddress(rigidCopy);
    for (std::size_t i = 0; i < rigidCopy.GetSize(); ++i) {
        mixMesh(rigidCopy[i]);
    }
    return h;
}

namespace {

[[nodiscard]] std::uint64_t SkinnedMeshFingerprint(const SkinnedMesh* mesh) noexcept {
    std::uint64_t h = Fnv64Begin();
    Fnv64Mix(h, reinterpret_cast<std::uintptr_t>(mesh));
    if (mesh != nullptr) {
        const auto& verts = mesh->GetVertices();
        const auto& inds = mesh->GetIndices();
        Fnv64Mix(h, static_cast<std::uint64_t>(verts.GetSize()));
        Fnv64Mix(h, static_cast<std::uint64_t>(inds.GetSize()));
        if (!verts.IsEmpty()) {
            const Vector3& p = verts[0].position;
            Fnv64Mix(h, static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(p.x)));
            Fnv64Mix(h, static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(p.y)));
            Fnv64Mix(h, static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(p.z)));
        }
    }
    return h;
}

[[nodiscard]] std::uint32_t FindSkinnedPackIndex(
        const Array<const SkinnedMesh*>& packKeys,
        const SkinnedMesh* mesh) noexcept {
    if (mesh == nullptr) {
        return UINT32_MAX;
    }
    for (std::size_t i = 0; i < packKeys.GetSize(); ++i) {
        if (packKeys[i] == mesh) {
            return static_cast<std::uint32_t>(i);
        }
    }
    return UINT32_MAX;
}

[[nodiscard]] std::uint32_t ComputeMaxInfluenceJointIndex(const SkinnedMesh& mesh) noexcept {
    std::uint32_t maxJoint = 0;
    const auto& verts = mesh.GetVertices();
    for (std::size_t vi = 0; vi < verts.GetSize(); ++vi) {
        for (std::size_t wi = 0; wi < 4; ++wi) {
            if (verts[vi].weights[wi] <= 1.0e-6F) {
                continue;
            }
            maxJoint = std::max(maxJoint, verts[vi].joints[wi]);
        }
    }
    return maxJoint;
}

void PackSkinnedMeshCpu(const SkinnedMesh& mesh, Array<float>& interleaved, Array<std::uint32_t>& meshIndices) {
    interleaved.Clear();
    meshIndices.Clear();
    const auto& verts = mesh.GetVertices();
    const auto& inds = mesh.GetIndices();
    if (verts.IsEmpty() || inds.IsEmpty()) {
        return;
    }
    const std::uint32_t vBase =
            static_cast<std::uint32_t>(interleaved.GetSize() / VulkanSceneVertexLayout::kFloatsPerVertex);
    for (std::size_t vi = 0; vi < verts.GetSize(); ++vi) {
        VulkanRendererGpu::AppendSkinnedVertexToInterleaved(verts[vi], interleaved);
    }
    for (std::size_t ii = 0; ii < inds.GetSize(); ++ii) {
        meshIndices.PushBack(vBase + inds[ii]);
    }
}

}  // namespace

VulkanCustomMeshPool::SkinnedMeshGpuPack* VulkanCustomMeshPool::FindSkinnedPackMutable(
        const SkinnedMesh* mesh) noexcept {
    if (mesh == nullptr) {
        return nullptr;
    }
    for (std::size_t i = 0; i < skinnedMeshPackKeys.GetSize(); ++i) {
        if (skinnedMeshPackKeys[i] == mesh) {
            return &skinnedMeshPacks[i];
        }
    }
    return nullptr;
}

const VulkanCustomMeshPool::SkinnedMeshGpuPack* VulkanCustomMeshPool::FindSkinnedPack(
        const SkinnedMesh* mesh) const noexcept {
    if (mesh == nullptr) {
        return nullptr;
    }
    for (std::size_t i = 0; i < skinnedMeshPackKeys.GetSize(); ++i) {
        if (skinnedMeshPackKeys[i] == mesh) {
            return &skinnedMeshPacks[i];
        }
    }
    return nullptr;
}

bool VulkanCustomMeshPool::PackCpuMatchesMesh(
        const SkinnedMeshGpuPack& pack,
        const SkinnedMesh* mesh) noexcept {
    if (mesh == nullptr || pack.cpuInterleaved.IsEmpty() || mesh->GetVertices().IsEmpty()) {
        return false;
    }
    if (pack.sourceVertexCount != 0U &&
        pack.sourceVertexCount != static_cast<std::uint32_t>(mesh->GetVertices().GetSize())) {
        return false;
    }
    const float* packed = pack.cpuInterleaved.GetData();
    const Vector3& ref = mesh->GetVertices()[0].position;
    constexpr float kEps = 1.0e-4F;
    return std::fabs(packed[0] - ref.x) < kEps && std::fabs(packed[1] - ref.y) < kEps &&
           std::fabs(packed[2] - ref.z) < kEps;
}

void VulkanCustomMeshPool::PackRigidKnownGeometry(Array<float>& interleaved, Array<std::uint32_t>& meshIndices) {
    interleaved.Clear();
    meshIndices.Clear();
    rigidSlices.Clear();

    StableSortPointersByAddress(knownRigidMeshes);

    for (std::size_t ui = 0; ui < knownRigidMeshes.GetSize(); ++ui) {
        const Mesh* mp = knownRigidMeshes[ui];
        if (mp == nullptr || mp->GetVertices().IsEmpty() || mp->GetIndices().IsEmpty()) {
            continue;
        }
        const std::uint32_t vBase =
                static_cast<std::uint32_t>(interleaved.GetSize() / VulkanSceneVertexLayout::kFloatsPerVertex);
        const std::uint32_t firstIdx = static_cast<std::uint32_t>(meshIndices.GetSize());
        const auto& verts = mp->GetVertices();
        const auto& inds = mp->GetIndices();
        for (std::size_t vi = 0; vi < verts.GetSize(); ++vi) {
            VulkanRendererGpu::AppendRigidMeshVertexToInterleaved(verts[vi], interleaved);
        }
        for (std::size_t ii = 0; ii < inds.GetSize(); ++ii) {
            meshIndices.PushBack(vBase + inds[ii]);
        }
        CustomMeshGpuSlice slice{};
        slice.firstIndex = firstIdx;
        slice.indexCount = static_cast<std::uint32_t>(inds.GetSize());
        slice.vertexOffset = 0;
        rigidSlices.Add(mp, slice);
    }
}

void VulkanCustomMeshPool::DestroySkinnedMeshPacks(const VkDevice device) noexcept {
    if (device == VK_NULL_HANDLE) {
        skinnedMeshPacks.Clear();
        skinnedMeshPackKeys.Clear();
        return;
    }
    for (std::size_t i = 0; i < skinnedMeshPacks.GetSize(); ++i) {
        DestroyBufferSet(skinnedMeshPacks[i].buffers, device);
        DestroyPackUploadStaging(skinnedMeshPacks[i].uploadStaging, device);
    }
    skinnedMeshPacks.Clear();
    skinnedMeshPackKeys.Clear();
}

void VulkanCustomMeshPool::RemoveStaleSkinnedMeshPacks(
        const std::uint64_t frameCounter,
        const std::uint32_t maxFramesInFlight) {
    for (std::size_t i = 0; i < skinnedMeshPackKeys.GetSize();) {
        const SkinnedMesh* key = skinnedMeshPackKeys[i];
        bool stillUsed = false;
        for (std::size_t j = 0; j < knownSkinnedMeshes.GetSize(); ++j) {
            if (knownSkinnedMeshes[j] == key) {
                stillUsed = true;
                break;
            }
        }
        if (stillUsed) {
            ++i;
            continue;
        }
        SkinnedMeshGpuPack& pack = skinnedMeshPacks[i];
        QueueRetire(MoveTemp(pack.buffers), frameCounter + static_cast<std::uint64_t>(maxFramesInFlight));
        DestroyPackUploadStaging(pack.uploadStaging, device);
        skinnedMeshPackKeys[i] = skinnedMeshPackKeys[skinnedMeshPackKeys.GetSize() - 1];
        skinnedMeshPackKeys.PopBack();
        skinnedMeshPacks[i] = MoveTemp(skinnedMeshPacks[skinnedMeshPacks.GetSize() - 1]);
        skinnedMeshPacks.PopBack();
    }
}

void VulkanCustomMeshPool::UpdateSkinnedMeshPacks(
        const std::uint64_t frameCounter,
        const std::uint32_t maxFramesInFlight) {
    for (std::size_t si = 0; si < knownSkinnedMeshes.GetSize(); ++si) {
        const SkinnedMesh* mesh = knownSkinnedMeshes[si];
        if (mesh == nullptr || mesh->GetVertices().IsEmpty() || mesh->GetIndices().IsEmpty()) {
            continue;
        }
        const std::uint64_t fp = SkinnedMeshFingerprint(mesh);
        SkinnedMeshGpuPack* pack = FindSkinnedPackMutable(mesh);
        if (pack != nullptr && pack->fingerprint == fp && pack->buffers.vertexBuffer != VK_NULL_HANDLE &&
            !pack->uploadPending && pack->gpuGeometryReady && PackCpuMatchesMesh(*pack, mesh)) {
            continue;
        }
        if (pack == nullptr) {
            skinnedMeshPackKeys.PushBack(mesh);
            SkinnedMeshGpuPack created{};
            skinnedMeshPacks.PushBack(MoveTemp(created));
            pack = &skinnedMeshPacks[skinnedMeshPacks.GetSize() - 1];
        }
        if (pack->buffers.vertexBuffer != VK_NULL_HANDLE || pack->buffers.indexBuffer != VK_NULL_HANDLE) {
            QueueRetire(MoveTemp(pack->buffers), frameCounter + static_cast<std::uint64_t>(maxFramesInFlight));
            pack->buffers = {};
        }
        PackSkinnedMeshCpu(*mesh, pack->cpuInterleaved, pack->cpuIndices);
        pack->maxInfluenceJointIndex = ComputeMaxInfluenceJointIndex(*mesh);
        pack->sourceVertexCount = static_cast<std::uint32_t>(mesh->GetVertices().GetSize());
        pack->sourceIndexCount = static_cast<std::uint32_t>(mesh->GetIndices().GetSize());
        pack->gpuGeometryReady = false;
        if (pack->cpuInterleaved.IsEmpty() || pack->cpuIndices.IsEmpty()) {
            pack->fingerprint = 0;
            pack->maxInfluenceJointIndex = 0;
            pack->sourceVertexCount = 0;
            pack->sourceIndexCount = 0;
            pack->uploadPending = false;
            pack->gpuGeometryReady = false;
            continue;
        }
        const VkDeviceSize vbSize = sizeof(float) * static_cast<std::size_t>(pack->cpuInterleaved.GetSize());
        const VkDeviceSize ibSize = sizeof(std::uint32_t) * static_cast<std::size_t>(pack->cpuIndices.GetSize());
        VulkanRendererGpu::CreateBuffer(
                physicalDevice,
                device,
                vbSize,
                VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                pack->buffers.vertexBuffer,
                pack->buffers.vertexMemory);
        VulkanRendererGpu::CreateBuffer(
                physicalDevice,
                device,
                ibSize,
                VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                pack->buffers.indexBuffer,
                pack->buffers.indexMemory);
        pack->buffers.vertexCapacityBytes = vbSize;
        pack->buffers.indexCapacityBytes = ibSize;
        pack->fingerprint = fp;
        pack->uploadPending = true;
    }
    RemoveStaleSkinnedMeshPacks(frameCounter, maxFramesInFlight);
}

void VulkanCustomMeshPool::RecordSkinnedMeshUploads(const VkCommandBuffer commandBuffer) {
    lastSkinnedStagingVertexBytes = 0;
    lastSkinnedStagingIndexBytes = 0;
    if (device == VK_NULL_HANDLE || commandBuffer == VK_NULL_HANDLE) {
        return;
    }

    for (std::size_t ki = 0; ki < skinnedMeshPackKeys.GetSize(); ++ki) {
        if (ki >= skinnedMeshPacks.GetSize()) {
            break;
        }
        SkinnedMeshGpuPack& pack = skinnedMeshPacks[ki];
        if (!pack.uploadPending || pack.buffers.vertexBuffer == VK_NULL_HANDLE ||
            pack.buffers.indexBuffer == VK_NULL_HANDLE) {
            continue;
        }
        const VkDeviceSize vbSize = sizeof(float) * static_cast<std::size_t>(pack.cpuInterleaved.GetSize());
        const VkDeviceSize ibSize = sizeof(std::uint32_t) * static_cast<std::size_t>(pack.cpuIndices.GetSize());
        if (vbSize == 0 || ibSize == 0) {
            pack.uploadPending = false;
            pack.gpuGeometryReady = false;
            continue;
        }
        EnsurePackUploadStaging(pack.uploadStaging, vbSize, ibSize);
        if (pack.uploadStaging.vertexMapped == nullptr || pack.uploadStaging.indexMapped == nullptr) {
            pack.uploadPending = false;
            pack.gpuGeometryReady = false;
            continue;
        }
        std::memcpy(pack.uploadStaging.vertexMapped, pack.cpuInterleaved.GetData(), static_cast<std::size_t>(vbSize));
        std::memcpy(pack.uploadStaging.indexMapped, pack.cpuIndices.GetData(), static_cast<std::size_t>(ibSize));

        VkBufferCopy vtxCopy{};
        vtxCopy.size = vbSize;
        vkCmdCopyBuffer(commandBuffer, pack.uploadStaging.vertexBuffer, pack.buffers.vertexBuffer, 1, &vtxCopy);

        VkBufferCopy idxCopy{};
        idxCopy.size = ibSize;
        vkCmdCopyBuffer(commandBuffer, pack.uploadStaging.indexBuffer, pack.buffers.indexBuffer, 1, &idxCopy);

        VkBufferMemoryBarrier barriers[2]{};
        barriers[0].sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        barriers[0].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barriers[0].dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT;
        barriers[0].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barriers[0].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barriers[0].buffer = pack.buffers.vertexBuffer;
        barriers[0].offset = 0;
        barriers[0].size = vbSize;

        barriers[1].sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        barriers[1].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barriers[1].dstAccessMask = VK_ACCESS_INDEX_READ_BIT;
        barriers[1].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barriers[1].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barriers[1].buffer = pack.buffers.indexBuffer;
        barriers[1].offset = 0;
        barriers[1].size = ibSize;

        vkCmdPipelineBarrier(
                commandBuffer,
                VK_PIPELINE_STAGE_TRANSFER_BIT,
                VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
                0,
                0,
                nullptr,
                2,
                barriers,
                0,
                nullptr);

        pack.uploadPending = false;
        pack.gpuGeometryReady = true;
    }
}

VulkanCustomMeshPool::SkinnedMeshBindings VulkanCustomMeshPool::TryGetSkinnedMeshBindings(
        const SkinnedMesh* mesh) const noexcept {
    const std::uint32_t packIndex = FindSkinnedPackIndex(skinnedMeshPackKeys, mesh);
    return TryGetSkinnedMeshBindingsByPackIndex(packIndex, mesh);
}

VulkanCustomMeshPool::SkinnedMeshBindings VulkanCustomMeshPool::TryGetSkinnedMeshBindingsByPackIndex(
        const std::uint32_t packIndex,
        const SkinnedMesh* expectedMesh) const noexcept {
    if (packIndex == UINT32_MAX || packIndex >= skinnedMeshPackKeys.GetSize()) {
        return {};
    }
    const SkinnedMesh* key = skinnedMeshPackKeys[packIndex];
    if (expectedMesh != nullptr && key != expectedMesh) {
        return {};
    }
    if (packIndex >= skinnedMeshPacks.GetSize()) {
        return {};
    }
    const SkinnedMeshGpuPack& pack = skinnedMeshPacks[packIndex];
    if (pack.uploadPending || !pack.gpuGeometryReady) {
        return {};
    }
    if (expectedMesh != nullptr && !PackCpuMatchesMesh(pack, expectedMesh)) {
        return {};
    }
    if (pack.buffers.vertexBuffer == VK_NULL_HANDLE || pack.buffers.indexBuffer == VK_NULL_HANDLE) {
        return {};
    }
    return SkinnedMeshBindings{
            .vertexBuffer = pack.buffers.vertexBuffer,
            .indexBuffer = pack.buffers.indexBuffer,
    };
}

std::uint32_t VulkanCustomMeshPool::TryGetSkinnedMeshRequiredJointCount(const SkinnedMesh* mesh) const noexcept {
    const SkinnedMeshGpuPack* pack = FindSkinnedPack(mesh);
    if (pack == nullptr) {
        return 0;
    }
    return pack->maxInfluenceJointIndex + 1U;
}

void VulkanCustomMeshPool::UpdateFromScene(
        const SceneRenderParams& scene,
        const std::uint64_t frameCounter,
        const std::uint32_t maxFramesInFlight) {
    if (device == VK_NULL_HANDLE) {
        return;
    }

    RegisterMeshesFromDraws(scene);
    const bool anyCustom = !knownRigidMeshes.IsEmpty() || !knownSkinnedMeshes.IsEmpty();

    if (!anyCustom) {
        if (active.vertexBuffer != VK_NULL_HANDLE || active.indexBuffer != VK_NULL_HANDLE) {
            QueueRetire(MoveTemp(active), frameCounter + static_cast<std::uint64_t>(maxFramesInFlight));
        }
        rigidSlices.Clear();
        RemoveStaleSkinnedMeshPacks(frameCounter, maxFramesInFlight);
        lastFingerprint = 0;
        uploadPending = false;
        pendingVertexBytes = 0;
        pendingIndexBytes = 0;
        return;
    }

    UpdateSkinnedMeshPacks(frameCounter, maxFramesInFlight);

    const std::uint64_t fp = ComputeRigidFingerprint();
    if (fp == lastFingerprint && active.vertexBuffer != VK_NULL_HANDLE && !uploadPending) {
        return;
    }
    lastFingerprint = fp;

    Array<float> interleaved;
    Array<std::uint32_t> meshIndices;
    PackRigidKnownGeometry(interleaved, meshIndices);

    const VkDeviceSize vbSize = sizeof(float) * static_cast<std::size_t>(interleaved.GetSize());
    const VkDeviceSize ibSize = sizeof(std::uint32_t) * static_cast<std::size_t>(meshIndices.GetSize());
    if (vbSize == 0 || ibSize == 0) {
        if (active.vertexBuffer != VK_NULL_HANDLE || active.indexBuffer != VK_NULL_HANDLE) {
            QueueRetire(MoveTemp(active), frameCounter + static_cast<std::uint64_t>(maxFramesInFlight));
        }
        rigidSlices.Clear();
        rigidCpuInterleaved.Clear();
        rigidCpuIndices.Clear();
        lastFingerprint = 0;
        uploadPending = false;
        pendingVertexBytes = 0;
        pendingIndexBytes = 0;
        return;
    }

    rigidCpuInterleaved = MoveTemp(interleaved);
    rigidCpuIndices = MoveTemp(meshIndices);
    pendingVertexBytes = vbSize;
    pendingIndexBytes = ibSize;

    EnsureDeviceCapacity(vbSize, ibSize, frameCounter, maxFramesInFlight);
    uploadPending = true;
}

void VulkanCustomMeshPool::RecordUploads(const VkCommandBuffer commandBuffer) {
    if (device == VK_NULL_HANDLE || commandBuffer == VK_NULL_HANDLE) {
        return;
    }

    RecordSkinnedMeshUploads(commandBuffer);

    if (!uploadPending) {
        return;
    }
    if (active.vertexBuffer == VK_NULL_HANDLE || active.indexBuffer == VK_NULL_HANDLE ||
        rigidCpuInterleaved.IsEmpty() || rigidCpuIndices.IsEmpty()) {
        uploadPending = false;
        return;
    }

    EnsureStagingCapacity(pendingVertexBytes, pendingIndexBytes);
    if (stagingVertex == VK_NULL_HANDLE || stagingIndex == VK_NULL_HANDLE || stagingVertexMapped == nullptr ||
        stagingIndexMapped == nullptr) {
        uploadPending = false;
        return;
    }
    std::memcpy(stagingVertexMapped, rigidCpuInterleaved.GetData(), static_cast<std::size_t>(pendingVertexBytes));
    std::memcpy(stagingIndexMapped, rigidCpuIndices.GetData(), static_cast<std::size_t>(pendingIndexBytes));

    VkBufferCopy vtxCopy{};
    vtxCopy.size = pendingVertexBytes;
    vkCmdCopyBuffer(commandBuffer, stagingVertex, active.vertexBuffer, 1, &vtxCopy);

    VkBufferCopy idxCopy{};
    idxCopy.size = pendingIndexBytes;
    vkCmdCopyBuffer(commandBuffer, stagingIndex, active.indexBuffer, 1, &idxCopy);

    VkBufferMemoryBarrier barriers[2]{};
    barriers[0].sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    barriers[0].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barriers[0].dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT;
    barriers[0].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[0].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[0].buffer = active.vertexBuffer;
    barriers[0].offset = 0;
    barriers[0].size = pendingVertexBytes;

    barriers[1].sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    barriers[1].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barriers[1].dstAccessMask = VK_ACCESS_INDEX_READ_BIT;
    barriers[1].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[1].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[1].buffer = active.indexBuffer;
    barriers[1].offset = 0;
    barriers[1].size = pendingIndexBytes;

    vkCmdPipelineBarrier(
            commandBuffer,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
            0,
            0,
            nullptr,
            2,
            barriers,
            0,
            nullptr);

    uploadPending = false;
}

void VulkanCustomMeshPool::ClearKnownMeshes() noexcept {
    knownRigidMeshes.Clear();
    knownSkinnedMeshes.Clear();
    rigidSlices.Clear();
    rigidCpuInterleaved.Clear();
    rigidCpuIndices.Clear();
    lastFingerprint = 0;
}

VulkanCustomMeshPool::Bindings VulkanCustomMeshPool::GetBindings() const noexcept {
    return Bindings{
            .vertexBuffer = active.vertexBuffer,
            .indexBuffer = active.indexBuffer,
    };
}

void VulkanCustomMeshPool::FillCustomDrawPacked(
        const SceneRenderParams& scene,
        Array<CustomMeshGpuSlice>& outOpaquePacked,
        Array<CustomMeshGpuSlice>& outTransparentPacked,
        Array<CustomMeshGpuSlice>& outWaterPacked) const {
    outOpaquePacked.Resize(scene.draws.GetSize());
    outTransparentPacked.Resize(scene.transparentDraws.GetSize());
    outWaterPacked.Resize(scene.waterDraws.GetSize());
    for (std::size_t i = 0; i < scene.draws.GetSize(); ++i) {
        outOpaquePacked[i] = CustomMeshGpuSlice{};
        const SceneDrawItem& d = scene.draws[i];
        if (d.mesh != SceneMeshSlot::Custom) {
            continue;
        }
        if (d.skinnedMesh) {
            outOpaquePacked[i] = ResolveSkinnedDrawSlice(d);
            continue;
        }
        if (d.customMesh) {
            outOpaquePacked[i] = ResolveRigidDrawSlice(d);
        }
    }
    for (std::size_t i = 0; i < scene.transparentDraws.GetSize(); ++i) {
        outTransparentPacked[i] = CustomMeshGpuSlice{};
        const SceneDrawItem& d = scene.transparentDraws[i];
        if (d.mesh != SceneMeshSlot::Custom) {
            continue;
        }
        if (d.skinnedMesh) {
            outTransparentPacked[i] = ResolveSkinnedDrawSlice(d);
            continue;
        }
        if (d.customMesh) {
            outTransparentPacked[i] = ResolveRigidDrawSlice(d);
        }
    }
    for (std::size_t i = 0; i < scene.waterDraws.GetSize(); ++i) {
        outWaterPacked[i] = CustomMeshGpuSlice{};
        const SceneDrawItem& d = scene.waterDraws[i].item;
        if (d.mesh != SceneMeshSlot::Custom) {
            continue;
        }
        if (d.skinnedMesh) {
            outWaterPacked[i] = ResolveSkinnedDrawSlice(d);
            continue;
        }
        if (d.customMesh) {
            outWaterPacked[i] = ResolveRigidDrawSlice(d);
        }
    }
}

CustomMeshGpuSlice VulkanCustomMeshPool::ResolveRigidDrawSlice(const SceneDrawItem& draw) const {
    if (!draw.customMesh) {
        return CustomMeshGpuSlice{};
    }
    const CustomMeshGpuSlice* base = rigidSlices.Find(draw.customMesh.Get());
    if (base == nullptr) {
        return CustomMeshGpuSlice{};
    }
    if (draw.submeshIndex == kSceneDrawFullSubmesh) {
        return *base;
    }
    const Array<MeshSubmesh>& submeshes = draw.customMesh->GetSubmeshes();
    if (draw.submeshIndex >= submeshes.GetSize()) {
        return *base;
    }
    const MeshSubmesh& sm = submeshes[draw.submeshIndex];
    CustomMeshGpuSlice slice = *base;
    slice.firstIndex += sm.indexOffset;
    slice.indexCount = sm.indexCount;
    return slice;
}

CustomMeshGpuSlice VulkanCustomMeshPool::ResolveSkinnedDrawSlice(const SceneDrawItem& draw) const {
    if (!draw.skinnedMesh) {
        return CustomMeshGpuSlice{};
    }
    const SkinnedMesh* meshPtr = draw.skinnedMesh.Get();
    const SkinnedMeshGpuPack* pack = FindSkinnedPack(meshPtr);
    if (pack == nullptr || !pack->gpuGeometryReady || pack->buffers.indexBuffer == VK_NULL_HANDLE ||
        pack->cpuIndices.IsEmpty()) {
        return CustomMeshGpuSlice{};
    }
    if (!PackCpuMatchesMesh(*pack, meshPtr)) {
        return CustomMeshGpuSlice{};
    }
    CustomMeshGpuSlice slice{};
    slice.skinnedMeshBinding = meshPtr;
    slice.skinnedPackIndex = FindSkinnedPackIndex(skinnedMeshPackKeys, meshPtr);
    slice.vertexOffset = 0;
    slice.firstIndex = 0;
    slice.indexCount = static_cast<std::uint32_t>(pack->cpuIndices.GetSize());
    if (draw.submeshIndex == kSceneDrawFullSubmesh) {
        return slice;
    }
    const Array<MeshSubmesh>& submeshes = draw.skinnedMesh->GetSubmeshes();
    if (draw.submeshIndex >= submeshes.GetSize()) {
        return slice;
    }
    const MeshSubmesh& sm = submeshes[draw.submeshIndex];
    slice.firstIndex = sm.indexOffset;
    slice.indexCount = sm.indexCount;
    return slice;
}

CustomMeshGpuSlice VulkanCustomMeshPool::TryResolveSkinnedDrawSlice(const SceneDrawItem& draw) const noexcept {
    return ResolveSkinnedDrawSlice(draw);
}

}  // namespace Spark
