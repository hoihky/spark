#include "spark/scene/assets/GameWorldAssetLoader.hpp"

#include "spark/core/HashMap.hpp"
#include "spark/core/Utility.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/material/GltfMaterial.hpp"
#include "spark/scene/assets/gltf/GltfRigidLoader.hpp"
#include "spark/scene/material/MaterialAssetLoader.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/animation/Skeleton.hpp"

#include <cstring>
#include <cstdio>
#include <sys/stat.h>

namespace Spark {

namespace {

bool IsRegularFile(const char* path) noexcept {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    struct stat st {};
    if (stat(path, &st) != 0) {
        return false;
    }
    return S_ISREG(st.st_mode);
}

[[nodiscard]] bool PathEndsWithInsensitive(const char* path, const char* suffix) {
    if (path == nullptr || suffix == nullptr) {
        return false;
    }
    const std::size_t lp = std::strlen(path);
    const std::size_t ls = std::strlen(suffix);
    if (lp < ls) {
        return false;
    }
    for (std::size_t i = 0; i < ls; ++i) {
        char a = path[lp - ls + i];
        char b = suffix[i];
        if (a >= 'A' && a <= 'Z') {
            a = static_cast<char>(a - 'A' + 'a');
        }
        if (b >= 'A' && b <= 'Z') {
            b = static_cast<char>(b - 'A' + 'a');
        }
        if (a != b) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool IsGltfPath(const char* path) {
    return PathEndsWithInsensitive(path, ".glb") || PathEndsWithInsensitive(path, ".gltf");
}

}  // namespace

GameWorldAssetLoader::GameWorldAssetLoader() = default;

GameWorldAssetLoader::~GameWorldAssetLoader() {
    Shutdown();
}

void GameWorldAssetLoader::Start() {
    if (started.exchange(true)) {
        return;
    }
    stop.store(false);
    worker = std::thread([this]() { WorkerLoop(); });
}

void GameWorldAssetLoader::Shutdown() {
    if (!started.exchange(false)) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(mutex);
        stop.store(true);
    }
    cv.notify_all();
    if (worker.joinable()) {
        worker.join();
    }
    std::lock_guard<std::mutex> lock(mutex);
    pendingJobs.Clear();
    completedGltf.Clear();
    completedSkinned.Clear();
    completedTextures.Clear();
    completedMeshes.Clear();
    completedMaterials.Clear();
    states.Clear();
    errors.Clear();
    completionCallbacks.Clear();
    cancelRequested.Clear();
    activeWorkerJobs.store(0, std::memory_order_release);
}

void GameWorldAssetLoader::EnqueuePendingLocked(const JobKey& key, const AssetLoadPriority priority) {
    PendingJob job{};
    job.key = key;
    job.priority = priority;
    pendingJobs.PushBack(MoveTemp(job));
    // Higher priority bubbles toward the front (FIFO among equal priorities).
    for (std::size_t i = pendingJobs.GetSize(); i > 1; --i) {
        const std::size_t index = i - 1;
        if (static_cast<int>(pendingJobs[index].priority) <= static_cast<int>(pendingJobs[index - 1].priority)) {
            break;
        }
        PendingJob swapped = MoveTemp(pendingJobs[index]);
        pendingJobs[index] = MoveTemp(pendingJobs[index - 1]);
        pendingJobs[index - 1] = MoveTemp(swapped);
    }
}

void GameWorldAssetLoader::PromotePendingLocked(const JobKey& key, const AssetLoadPriority priority) {
    for (std::size_t i = 0; i < pendingJobs.GetSize(); ++i) {
        if (pendingJobs[i].key == key) {
            if (static_cast<int>(pendingJobs[i].priority) >= static_cast<int>(priority)) {
                return;
            }
            PendingJob job = MoveTemp(pendingJobs[i]);
            pendingJobs.RemoveAt(i);
            job.priority = priority;
            EnqueuePendingLocked(job.key, job.priority);
            return;
        }
    }
}

bool GameWorldAssetLoader::IsCancelRequestedLocked(const JobKey& key) const {
    if (const bool* flag = cancelRequested.Find(key)) {
        return *flag;
    }
    return false;
}

bool GameWorldAssetLoader::CancelLoadLocked(const JobKey& key) {
    const AssetLoadState state = GetStateLocked(key);
    if (state == AssetLoadState::Queued) {
        for (std::size_t i = 0; i < pendingJobs.GetSize(); ++i) {
            if (pendingJobs[i].key == key) {
                pendingJobs.RemoveAt(i);
                break;
            }
        }
        cancelRequested.Remove(key);
        states.Add(key, AssetLoadState::Cancelled);
        return true;
    }
    if (state == AssetLoadState::Loading) {
        cancelRequested.Add(key, true);
        return true;
    }
    return false;
}

bool GameWorldAssetLoader::BeginCommitOrDiscardLocked(const JobKey& key, AssetLoadState& outState) {
    if (IsCancelRequestedLocked(key)) {
        cancelRequested.Remove(key);
        states.Add(key, AssetLoadState::Cancelled);
        outState = AssetLoadState::Cancelled;
        return false;
    }
    outState = AssetLoadState::Ready;
    return true;
}

void GameWorldAssetLoader::RequestAsset(
        const JobKey& key,
        AssetLoadCallback callback,
        const AssetLoadPriority priority) {
    if (key.path.IsEmpty()) {
        return;
    }
    if (!started.load()) {
        Start();
    }

    AssetLoadState existing = AssetLoadState::None;
    Utf8String existingError;
    bool dispatchReady = false;
    bool dispatchFailed = false;
    {
        std::lock_guard<std::mutex> lock(mutex);
        cancelRequested.Remove(key);
        existing = GetStateLocked(key);
        if (existing == AssetLoadState::Ready) {
            dispatchReady = callback.IsBound();
        } else if (existing == AssetLoadState::Failed || existing == AssetLoadState::Cancelled) {
            if (callback.IsBound() && existing == AssetLoadState::Failed) {
                dispatchFailed = true;
                if (const Utf8String* err = errors.Find(key)) {
                    existingError = *err;
                }
            } else {
                existing = AssetLoadState::None;
            }
        }

        if (callback.IsBound()) {
            if (Array<AssetLoadCallback>* pending = completionCallbacks.Find(key)) {
                pending->PushBack(callback);
            } else {
                Array<AssetLoadCallback> batch{};
                batch.PushBack(callback);
                completionCallbacks.Add(key, MoveTemp(batch));
            }
        }

        if (existing == AssetLoadState::Ready || (existing == AssetLoadState::Failed && callback.IsBound())) {
            // Immediate dispatch after releasing the lock.
        } else if (existing == AssetLoadState::Queued) {
            PromotePendingLocked(key, priority);
        } else if (existing == AssetLoadState::Loading) {
            // Already decoding; callback (if any) will fire on completion.
        } else {
            states.Add(key, AssetLoadState::Queued);
            EnqueuePendingLocked(key, priority);
            cv.notify_one();
        }
    }

    if (dispatchReady) {
        DispatchCompletion(key, AssetLoadState::Ready, {});
    } else if (dispatchFailed) {
        DispatchCompletion(key, AssetLoadState::Failed, existingError);
    }
}

void GameWorldAssetLoader::RequestLoad(const AssetLoadRequest& request) {
    if (request.path == nullptr || request.path[0] == '\0') {
        return;
    }
    if (request.kind == AssetLoadJobKind::Texture && !IsRegularFile(request.path)) {
        return;
    }
    if (request.kind == AssetLoadJobKind::MeshObj && IsGltfPath(request.path)) {
        return;
    }
    RequestAsset(JobKey{Utf8String(request.path), request.kind}, request.callback, request.priority);
}

void GameWorldAssetLoader::RequestGltf(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::Gltf}, {});
}

void GameWorldAssetLoader::RequestSkinnedGltf(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::SkinnedGltf}, {});
}

void GameWorldAssetLoader::RequestTexture(const char* path) {
    if (path == nullptr || path[0] == '\0' || !IsRegularFile(path)) {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::Texture}, {});
}

void GameWorldAssetLoader::InvalidateAssetLoadState(const char* path, const AssetLoadJobKind kind) {
    if (path == nullptr || path[0] == '\0') {
        return;
    }
    const JobKey key{Utf8String(path), kind};
    std::lock_guard<std::mutex> lock(mutex);
    states.Remove(key);
    errors.Remove(key);
    cancelRequested.Remove(key);
}

void GameWorldAssetLoader::RequestMaterial(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::Material}, {});
}

void GameWorldAssetLoader::OnMaterialReady(const char* path, AssetLoadCallback callback) {
    if (path == nullptr || path[0] == '\0' || !callback.IsBound()) {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::Material}, callback);
}

void GameWorldAssetLoader::RequestMeshObj(const char* path) {
    if (path == nullptr || path[0] == '\0' || IsGltfPath(path)) {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::MeshObj}, {});
}

void GameWorldAssetLoader::OnGltfReady(const char* path, AssetLoadCallback callback) {
    if (path == nullptr || path[0] == '\0' || !callback.IsBound()) {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::Gltf}, callback);
}

void GameWorldAssetLoader::OnSkinnedGltfReady(const char* path, AssetLoadCallback callback) {
    if (path == nullptr || path[0] == '\0' || !callback.IsBound()) {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::SkinnedGltf}, callback);
}

void GameWorldAssetLoader::OnTextureReady(const char* path, AssetLoadCallback callback) {
    if (path == nullptr || path[0] == '\0' || !callback.IsBound()) {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), AssetLoadJobKind::Texture}, callback);
}

void GameWorldAssetLoader::OnAssetReady(const char* path, const AssetLoadJobKind kind, AssetLoadCallback callback) {
    if (path == nullptr || path[0] == '\0' || !callback.IsBound()) {
        return;
    }
    RequestAsset(JobKey{Utf8String(path), kind}, callback);
}

bool GameWorldAssetLoader::CancelLoad(const char* path, const AssetLoadJobKind kind) {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    const JobKey key{Utf8String(path), kind};
    Array<AssetLoadCallback> callbacks;
    bool cancelledQueued = false;
    {
        std::lock_guard<std::mutex> lock(mutex);
        const AssetLoadState before = GetStateLocked(key);
        if (!CancelLoadLocked(key)) {
            return false;
        }
        cancelledQueued = (before == AssetLoadState::Queued);
        if (cancelledQueued) {
            if (Array<AssetLoadCallback>* pending = completionCallbacks.Find(key)) {
                callbacks = MoveTemp(*pending);
                pending->Clear();
            }
        }
    }
    if (cancelledQueued) {
        AssetLoadEvent event{};
        event.path = key.path;
        event.kind = key.kind;
        event.state = AssetLoadState::Cancelled;
        for (std::size_t i = 0; i < callbacks.GetSize(); ++i) {
            callbacks[i].Invoke(event);
        }
        if (globalListener != nullptr) {
            globalListener->OnAssetLoadCompleted(event);
        }
    }
    return true;
}

void GameWorldAssetLoader::CancelAllQueued() {
    Array<JobKey> cancelledKeys;
    Array<Array<AssetLoadCallback>> cancelledCallbacks;
    {
        std::lock_guard<std::mutex> lock(mutex);
        cancelledKeys.Reserve(pendingJobs.GetSize());
        for (std::size_t i = 0; i < pendingJobs.GetSize(); ++i) {
            cancelledKeys.PushBack(pendingJobs[i].key);
        }
        pendingJobs.Clear();
        // In-flight jobs: mark cancel so Pump discards decode results.
        // (HashMap has no full iterate API here — callers also use CancelLoad per path when needed.)
        for (std::size_t i = 0; i < cancelledKeys.GetSize(); ++i) {
            const JobKey& key = cancelledKeys[i];
            states.Add(key, AssetLoadState::Cancelled);
            cancelRequested.Remove(key);
            Array<AssetLoadCallback> callbacks{};
            if (Array<AssetLoadCallback>* pending = completionCallbacks.Find(key)) {
                callbacks = MoveTemp(*pending);
                pending->Clear();
            }
            cancelledCallbacks.PushBack(MoveTemp(callbacks));
        }
    }
    for (std::size_t i = 0; i < cancelledKeys.GetSize(); ++i) {
        AssetLoadEvent event{};
        event.path = cancelledKeys[i].path;
        event.kind = cancelledKeys[i].kind;
        event.state = AssetLoadState::Cancelled;
        const Array<AssetLoadCallback>& callbacks = cancelledCallbacks[i];
        for (std::size_t c = 0; c < callbacks.GetSize(); ++c) {
            callbacks[c].Invoke(event);
        }
        if (globalListener != nullptr) {
            globalListener->OnAssetLoadCompleted(event);
        }
    }
}

AssetLoadState GameWorldAssetLoader::GetState(const char* path, const AssetLoadJobKind kind) const {
    if (path == nullptr) {
        return AssetLoadState::None;
    }
    const JobKey key{Utf8String(path), kind};
    std::lock_guard<std::mutex> lock(mutex);
    return GetStateLocked(key);
}

Utf8String GameWorldAssetLoader::GetLoadError(const char* path, const AssetLoadJobKind kind) const {
    if (path == nullptr) {
        return {};
    }
    const JobKey key{Utf8String(path), kind};
    std::lock_guard<std::mutex> lock(mutex);
    if (const Utf8String* err = errors.Find(key)) {
        return *err;
    }
    return {};
}

bool GameWorldAssetLoader::IsGltfReady(const char* path) const {
    return GetState(path, AssetLoadJobKind::Gltf) == AssetLoadState::Ready;
}

bool GameWorldAssetLoader::IsSkinnedGltfReady(const char* path) const {
    return GetState(path, AssetLoadJobKind::SkinnedGltf) == AssetLoadState::Ready;
}

bool GameWorldAssetLoader::IsTextureReady(const char* path) const {
    return GetState(path, AssetLoadJobKind::Texture) == AssetLoadState::Ready;
}

bool GameWorldAssetLoader::IsMeshReady(const char* path) const {
    return GetState(path, AssetLoadJobKind::MeshObj) == AssetLoadState::Ready;
}

std::size_t GameWorldAssetLoader::GetPendingJobCount() const noexcept {
    std::lock_guard<std::mutex> lock(mutex);
    return pendingJobs.GetSize();
}

std::size_t GameWorldAssetLoader::GetOutstandingLoadCount() const noexcept {
    return GetPendingJobCount() + activeWorkerJobs.load(std::memory_order_acquire);
}

void GameWorldAssetLoader::DispatchCompletion(
        const JobKey& key,
        const AssetLoadState state,
        const Utf8String& errorMessage) {
    Array<AssetLoadCallback> callbacks;
    IAssetLoadListener* listener = nullptr;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (Array<AssetLoadCallback>* pending = completionCallbacks.Find(key)) {
            callbacks = MoveTemp(*pending);
            pending->Clear();
        }
        listener = globalListener;
    }

    AssetLoadEvent event{};
    event.path = key.path;
    event.kind = key.kind;
    event.state = state;
    event.errorMessage = errorMessage;

    for (std::size_t i = 0; i < callbacks.GetSize(); ++i) {
        callbacks[i].Invoke(event);
    }
    if (listener != nullptr) {
        listener->OnAssetLoadCompleted(event);
    }
}

bool GameWorldAssetLoader::IsMaterialReady(const char* path) const {
    return GetState(path, AssetLoadJobKind::Material) == AssetLoadState::Ready;
}

void GameWorldAssetLoader::Pump(GameWorld& world) {
    Array<CompletedGltf> gltfBatch;
    Array<CompletedSkinned> skinnedBatch;
    Array<CompletedTexture> texBatch;
    Array<CompletedMesh> meshBatch;
    Array<CompletedMaterial> materialBatch;
    {
        std::lock_guard<std::mutex> lock(mutex);
        gltfBatch = MoveTemp(completedGltf);
        skinnedBatch = MoveTemp(completedSkinned);
        texBatch = MoveTemp(completedTextures);
        meshBatch = MoveTemp(completedMeshes);
        materialBatch = MoveTemp(completedMaterials);
        completedGltf.Clear();
        completedSkinned.Clear();
        completedTextures.Clear();
        completedMeshes.Clear();
        completedMaterials.Clear();
    }

    for (std::size_t i = 0; i < gltfBatch.GetSize(); ++i) {
        const CompletedGltf& c = gltfBatch[i];
        const JobKey key{c.path, AssetLoadJobKind::Gltf};
        activeWorkerJobs.fetch_sub(1, std::memory_order_acq_rel);
        AssetLoadState commitState = AssetLoadState::Ready;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!BeginCommitOrDiscardLocked(key, commitState)) {
                // Cancelled while decoding.
            } else if (!(c.ok && c.asset.mesh)) {
                states.Add(key, AssetLoadState::Failed);
                if (!c.errorMessage.IsEmpty()) {
                    errors.Add(key, c.errorMessage);
                }
                commitState = AssetLoadState::Failed;
            } else {
                states.Add(key, AssetLoadState::Ready);
            }
        }
        if (commitState == AssetLoadState::Cancelled) {
            DispatchCompletion(key, AssetLoadState::Cancelled, {});
            continue;
        }
        if (commitState == AssetLoadState::Ready) {
            world.Assets().RegisterGltf(c.asset, c.path.CStr());
            DispatchCompletion(key, AssetLoadState::Ready, {});
        } else {
            if (!c.errorMessage.IsEmpty()) {
                std::fprintf(stderr, "Spark: async glTF load failed: %s\n", c.errorMessage.CStr());
            }
            DispatchCompletion(key, AssetLoadState::Failed, c.errorMessage);
        }
    }

    for (std::size_t i = 0; i < skinnedBatch.GetSize(); ++i) {
        const CompletedSkinned& c = skinnedBatch[i];
        const JobKey key{c.path, AssetLoadJobKind::SkinnedGltf};
        activeWorkerJobs.fetch_sub(1, std::memory_order_acq_rel);
        AssetLoadState commitState = AssetLoadState::Ready;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!BeginCommitOrDiscardLocked(key, commitState)) {
            } else if (!(c.ok && c.asset.mesh && c.asset.skeleton)) {
                states.Add(key, AssetLoadState::Failed);
                if (!c.errorMessage.IsEmpty()) {
                    errors.Add(key, c.errorMessage);
                }
                commitState = AssetLoadState::Failed;
            } else {
                states.Add(key, AssetLoadState::Ready);
            }
        }
        if (commitState == AssetLoadState::Cancelled) {
            DispatchCompletion(key, AssetLoadState::Cancelled, {});
            continue;
        }
        if (commitState == AssetLoadState::Ready) {
            world.Assets().RegisterSkinnedGltf(c.asset, c.path.CStr());
            DispatchCompletion(key, AssetLoadState::Ready, {});
        } else {
            if (!c.errorMessage.IsEmpty()) {
                std::fprintf(stderr, "Spark: async skinned glTF load failed: %s\n", c.errorMessage.CStr());
            }
            DispatchCompletion(key, AssetLoadState::Failed, c.errorMessage);
        }
    }

    for (std::size_t i = 0; i < texBatch.GetSize(); ++i) {
        const CompletedTexture& c = texBatch[i];
        const JobKey key{c.path, AssetLoadJobKind::Texture};
        activeWorkerJobs.fetch_sub(1, std::memory_order_acq_rel);
        AssetLoadState commitState = AssetLoadState::Ready;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!BeginCommitOrDiscardLocked(key, commitState)) {
            } else if (!(c.ok && c.texture)) {
                states.Add(key, AssetLoadState::Failed);
                if (!c.errorMessage.IsEmpty()) {
                    errors.Add(key, c.errorMessage);
                }
                commitState = AssetLoadState::Failed;
            } else {
                states.Add(key, AssetLoadState::Ready);
            }
        }
        if (commitState == AssetLoadState::Cancelled) {
            DispatchCompletion(key, AssetLoadState::Cancelled, {});
            continue;
        }
        if (commitState == AssetLoadState::Ready) {
            world.Assets().RegisterTexture(c.texture, c.path.CStr());
            DispatchCompletion(key, AssetLoadState::Ready, {});
        } else {
            if (!c.errorMessage.IsEmpty()) {
                std::fprintf(stderr, "Spark: async texture load failed: %s\n", c.errorMessage.CStr());
            }
            DispatchCompletion(key, AssetLoadState::Failed, c.errorMessage);
        }
    }

    for (std::size_t i = 0; i < meshBatch.GetSize(); ++i) {
        const CompletedMesh& c = meshBatch[i];
        const JobKey key{c.path, AssetLoadJobKind::MeshObj};
        activeWorkerJobs.fetch_sub(1, std::memory_order_acq_rel);
        AssetLoadState commitState = AssetLoadState::Ready;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!BeginCommitOrDiscardLocked(key, commitState)) {
            } else if (!(c.ok && c.mesh)) {
                states.Add(key, AssetLoadState::Failed);
                commitState = AssetLoadState::Failed;
            } else {
                states.Add(key, AssetLoadState::Ready);
            }
        }
        if (commitState == AssetLoadState::Cancelled) {
            DispatchCompletion(key, AssetLoadState::Cancelled, {});
            continue;
        }
        if (commitState == AssetLoadState::Ready) {
            world.Assets().RegisterMesh(c.mesh, c.path.CStr());
            DispatchCompletion(key, AssetLoadState::Ready, {});
        } else {
            DispatchCompletion(key, AssetLoadState::Failed, {});
        }
    }

    for (std::size_t i = 0; i < materialBatch.GetSize(); ++i) {
        const CompletedMaterial& c = materialBatch[i];
        const JobKey key{c.path, AssetLoadJobKind::Material};
        activeWorkerJobs.fetch_sub(1, std::memory_order_acq_rel);
        AssetLoadState commitState = AssetLoadState::Ready;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!BeginCommitOrDiscardLocked(key, commitState)) {
            } else if (!c.ok) {
                states.Add(key, AssetLoadState::Failed);
                if (!c.errorMessage.IsEmpty()) {
                    errors.Add(key, c.errorMessage);
                }
                commitState = AssetLoadState::Failed;
            } else {
                states.Add(key, AssetLoadState::Ready);
            }
        }
        if (commitState == AssetLoadState::Cancelled) {
            DispatchCompletion(key, AssetLoadState::Cancelled, {});
            continue;
        }
        if (commitState == AssetLoadState::Ready) {
            MaterialAsset asset = c.payload.asset;
            const Utf8String resolvedPath = MaterialAssetLoader::ResolveReadablePath(c.path.CStr());
            MaterialAssetLoader::ResolveMaterialTextures(
                    world.Assets().Cache(), resolvedPath.CStr(), c.payload.slot, asset);
            world.Assets().RegisterMaterial(asset, c.path.CStr());
            DispatchCompletion(key, AssetLoadState::Ready, {});
        } else {
            if (!c.errorMessage.IsEmpty()) {
                std::fprintf(stderr, "Spark: async material load failed: %s\n", c.errorMessage.CStr());
            }
            DispatchCompletion(key, AssetLoadState::Failed, c.errorMessage);
        }
    }
}

void GameWorldAssetLoader::WorkerLoop() {
    for (;;) {
        PendingJob job{};
        {
            std::unique_lock<std::mutex> lock(mutex);
            cv.wait(lock, [this]() { return stop.load() || !pendingJobs.IsEmpty(); });
            if (stop.load() && pendingJobs.IsEmpty()) {
                return;
            }
            job = pendingJobs[0];
            pendingJobs.RemoveAt(0);
            SetStateLocked(job.key, AssetLoadState::Loading);
        }
        activeWorkerJobs.fetch_add(1, std::memory_order_acq_rel);

        switch (job.key.kind) {
            case AssetLoadJobKind::Gltf: {
                CompletedGltf result{};
                result.path = job.key.path;
                GltfRigidLoadResult loaded{};
                result.ok = GltfRigidLoader{}.LoadFromFile(job.key.path.CStr(), loaded);
                if (result.ok && loaded.mesh) {
                    result.asset.mesh = loaded.mesh;
                    result.asset.materials = loaded.materials;
                } else {
                    result.ok = false;
                    result.errorMessage = loaded.errorMessage;
                }
                std::lock_guard<std::mutex> lock(mutex);
                completedGltf.PushBack(MoveTemp(result));
                break;
            }
            case AssetLoadJobKind::SkinnedGltf: {
                CompletedSkinned result{};
                result.path = job.key.path;
                SkinnedMesh mesh;
                Skeleton skeleton;
                GltfMaterialDesc material{};
                Array<GltfMaterialDesc> materials;
                Array<Utf8String> materialVariantNames;
                std::uint32_t walkClip = 0;
                Quaternion bindUp{};
                float facingYaw = 0.0F;
                Utf8String loadError;
                result.ok = TryLoadSkinnedCharacterFromGltf(
                        job.key.path.CStr(),
                        mesh,
                        skeleton,
                        nullptr,
                        &material,
                        &walkClip,
                        &bindUp,
                        &facingYaw,
                        &materials,
                        &materialVariantNames,
                        &loadError);
                if (result.ok) {
                    result.asset.mesh = MakeShared<SkinnedMesh>(MoveTemp(mesh));
                    result.asset.skeleton = MakeShared<Skeleton>(MoveTemp(skeleton));
                    result.asset.materials = materials;
                    if (result.asset.materials.IsEmpty()) {
                        result.asset.PrimaryMaterialMutable() = material;
                    }
                    result.asset.materialVariantNames = materialVariantNames;
                    result.asset.walkClipIndex = walkClip;
                    result.asset.bindUpAlignment = bindUp;
                    result.asset.bindFacingYawOffset = facingYaw;
                } else {
                    result.errorMessage = loadError;
                }
                std::lock_guard<std::mutex> lock(mutex);
                completedSkinned.PushBack(MoveTemp(result));
                break;
            }
            case AssetLoadJobKind::Texture: {
                CompletedTexture result{};
                result.path = job.key.path;
                auto tex = MakeShared<Texture2D>();
                result.ok = Texture2D::TryLoadFromFile(job.key.path.CStr(), *tex);
                if (result.ok) {
                    result.texture = tex;
                } else {
                    result.errorMessage = Utf8String("Failed to decode texture: ");
                    result.errorMessage.AppendUtf8(job.key.path.CStr());
                }
                std::lock_guard<std::mutex> lock(mutex);
                completedTextures.PushBack(MoveTemp(result));
                break;
            }
            case AssetLoadJobKind::MeshObj: {
                CompletedMesh result{};
                result.path = job.key.path;
                auto mesh = MakeShared<Mesh>(job.key.path);
                result.ok = Mesh::TryLoadFromObj(job.key.path.CStr(), *mesh);
                if (result.ok) {
                    result.mesh = mesh;
                }
                std::lock_guard<std::mutex> lock(mutex);
                completedMeshes.PushBack(MoveTemp(result));
                break;
            }
            case AssetLoadJobKind::Material: {
                CompletedMaterial result{};
                result.path = job.key.path;
                result.ok = MaterialAssetLoader::TryDecodeFromFile(job.key.path.CStr(), result.payload);
                if (!result.ok) {
                    result.errorMessage = Utf8String("Failed to decode material asset: ");
                    result.errorMessage.AppendUtf8(job.key.path.CStr());
                }
                std::lock_guard<std::mutex> lock(mutex);
                completedMaterials.PushBack(MoveTemp(result));
                break;
            }
        }
    }
}

void GameWorldAssetLoader::SetStateLocked(const JobKey& key, const AssetLoadState state) {
    states.Add(key, state);
}

AssetLoadState GameWorldAssetLoader::GetStateLocked(const JobKey& key) const {
    if (const AssetLoadState* st = states.Find(key)) {
        return *st;
    }
    return AssetLoadState::None;
}

}  // namespace Spark
