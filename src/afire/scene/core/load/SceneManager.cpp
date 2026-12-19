#include "afire/scene/core/load/SceneManager.hpp"

#include "afire/core/Utility.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/world/SpawnPointComponent.hpp"
#include "afire/scene/prefab/PrefabInstantiator.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"

#include <algorithm>
#include <cstring>

namespace Afire {

SceneManager::SceneManager(GameWorld& inWorld) : world(inWorld), prefabInstantiator(*this) {}

void SceneManager::OnDeferredComponentStatic(
        GameObject* object, const ComponentRecord& record, void* userData) {
    if (object == nullptr || userData == nullptr) {
        return;
    }
    auto* instance = static_cast<LoadedSceneInstance*>(userData);
    PendingComponentRestore pending{};
    pending.object = object;
    pending.record = record;
    instance->pendingComponents.PushBack(MoveTemp(pending));
}

void SceneManager::TagSubtreeSceneInstance(GameObject* root, const SceneInstanceId id) noexcept {
    if (root == nullptr) {
        return;
    }
    root->SetSceneInstanceId(id);
    const Array<GameObject*>& ch = root->GetChildren();
    for (std::size_t i = 0; i < ch.GetSize(); ++i) {
        TagSubtreeSceneInstance(ch[i], id);
    }
}

SceneManager::LoadedSceneInstance* SceneManager::FindInstance(const SceneInstanceId id) noexcept {
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        if (instances[i].id == id) {
            return &instances[i];
        }
    }
    return nullptr;
}

const SceneManager::LoadedSceneInstance* SceneManager::FindInstance(const SceneInstanceId id) const noexcept {
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        if (instances[i].id == id) {
            return &instances[i];
        }
    }
    return nullptr;
}

void SceneManager::RetryPendingComponents(LoadedSceneInstance& instance) {
    if (instance.pendingComponents.IsEmpty()) {
        return;
    }
    SceneApplyContext ctx{};
    ctx.assetsRoot = instance.options.assetsRoot;
    ctx.sceneInstanceId = instance.id;
    ctx.assetLoader = &world.Assets().Loader();
    ctx.onDeferredComponent = nullptr;

    Array<PendingComponentRestore> stillPending;
    for (std::size_t i = 0; i < instance.pendingComponents.GetSize(); ++i) {
        PendingComponentRestore pending = instance.pendingComponents[i];
        if (pending.object == nullptr) {
            continue;
        }
        const IComponentSnapshotHandler* handler =
                ComponentSnapshotRegistry::Default().FindByTag(pending.record.kind.CStr());
        if (handler == nullptr) {
            continue;
        }
        if (handler->TryRestore(*pending.object, pending.record, world, ctx)) {
            continue;
        }
        if (std::strcmp(pending.record.kind.CStr(), "skinned_mesh") != 0) {
            instance.failed = true;
        }
        stillPending.PushBack(MoveTemp(pending));
    }
    instance.pendingComponents = MoveTemp(stillPending);
}

void SceneManager::FinalizeInstanceReadyState(LoadedSceneInstance& instance) {
    if (instance.failed) {
        instance.ready = false;
        return;
    }
    if (instance.pendingComponents.IsEmpty()) {
        instance.ready = true;
    }
}

void SceneManager::ApplyDocumentInstance(
        const SceneDocument& document,
        LoadedSceneInstance& instance,
        const SceneLoadOptions& options) {
    SceneDeserializer deserializer;
    SceneApplyContext ctx{};
    ctx.assetsRoot = options.assetsRoot != nullptr && options.assetsRoot[0] != '\0' ? options.assetsRoot
                    : (!document.header.assetsRoot.IsEmpty() ? document.header.assetsRoot.CStr() : nullptr);
    ctx.sceneInstanceId = instance.id;
    ctx.assetLoader = &world.Assets().Loader();
    ctx.onDeferredComponent = OnDeferredComponentStatic;
    ctx.deferredUserData = &instance;

    HashMap<std::uint64_t, GameObject*> idMap;
    if (!deserializer.Apply(document, world, ctx, &idMap)) {
        instance.failed = true;
        return;
    }

    instance.rootObjects.Clear();
    for (std::size_t ei = 0; ei < document.entities.GetSize(); ++ei) {
        const EntityRecord& entity = document.entities[ei];
        if (entity.parentId >= 0) {
            continue;
        }
        if (GameObject* const* found = idMap.Find(entity.id); found != nullptr && *found != nullptr) {
            instance.rootObjects.PushBack(*found);
            TagSubtreeSceneInstance(*found, instance.id);
        }
    }
    RetryPendingComponents(instance);
    FinalizeInstanceReadyState(instance);
}

SceneInstanceId SceneManager::BeginLoadSceneInternal(
        const SceneDocument& document,
        const char* path,
        const SceneLoadOptions& options) {
    LoadedSceneInstance instance{};
    instance.id = AllocateInstanceId();
    instance.filePath = Utf8String(path != nullptr ? path : "");
    instance.name = !options.sceneName.IsEmpty() ? options.sceneName
                                                  : (!document.header.name.IsEmpty() ? document.header.name
                                                                                     : instance.filePath);
    instance.options = options;
    if (options.assetsRoot != nullptr && options.assetsRoot[0] != '\0') {
        instance.ownedAssetsRoot = Utf8String(options.assetsRoot);
    } else if (!document.header.assetsRoot.IsEmpty()) {
        instance.ownedAssetsRoot = document.header.assetsRoot;
    }
    if (!instance.ownedAssetsRoot.IsEmpty()) {
        instance.options.assetsRoot = instance.ownedAssetsRoot.CStr();
    } else {
        instance.options.assetsRoot = nullptr;
    }
    ApplyDocumentInstance(document, instance, instance.options);
    assetLedger.OnInstanceLoaded(
            world,
            instance.id,
            document,
            instance.options.assetsRoot);
    instances.PushBack(MoveTemp(instance));
    return instances.GetLast().id;
}

SceneInstanceId SceneManager::LoadSceneFromFile(const char* path, const SceneLoadOptions& options) {
    if (path == nullptr) {
        return kInvalidSceneInstanceId;
    }
    SceneDocument document;
    SceneDeserializer deserializer;
    if (!deserializer.ReadFromFile(path, document)) {
        return kInvalidSceneInstanceId;
    }
    if (!options.additive) {
        UnloadAllScenes();
    }
    const SceneInstanceId id = BeginLoadSceneInternal(document, path, options);
    LoadedSceneInstance* instance = FindInstance(id);
    if (instance == nullptr) {
        return kInvalidSceneInstanceId;
    }
    constexpr int kMaxPumpIterations = 100000;
    for (int i = 0; i < kMaxPumpIterations && !instance->ready && !instance->failed; ++i) {
        Pump();
    }
    if (!instance->ready) {
        UnloadScene(id);
        return kInvalidSceneInstanceId;
    }
    return id;
}

SceneInstanceId SceneManager::BeginLoadSceneAsync(const char* path, const SceneLoadOptions& options) {
    if (path == nullptr) {
        return kInvalidSceneInstanceId;
    }
    SceneDocument document;
    SceneDeserializer deserializer;
    if (!deserializer.ReadFromFile(path, document)) {
        return kInvalidSceneInstanceId;
    }
    return BeginLoadSceneAsync(document, path, options);
}

SceneInstanceId SceneManager::BeginLoadSceneAsync(
        const SceneDocument& document,
        const char* path,
        const SceneLoadOptions& options) {
    if (path == nullptr) {
        return kInvalidSceneInstanceId;
    }
    if (!options.additive) {
        UnloadAllScenes();
    }
    return BeginLoadSceneInternal(document, path, options);
}

void SceneManager::Pump() {
    world.Assets().Pump();
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        LoadedSceneInstance& instance = instances[i];
        if (instance.ready || instance.failed) {
            continue;
        }
        RetryPendingComponents(instance);
        FinalizeInstanceReadyState(instance);
    }
}

bool SceneManager::IsSceneReady(const SceneInstanceId instanceId) const noexcept {
    const LoadedSceneInstance* instance = FindInstance(instanceId);
    return instance != nullptr && instance->ready && !instance->failed;
}

bool SceneManager::HasSceneFailed(const SceneInstanceId instanceId) const noexcept {
    const LoadedSceneInstance* instance = FindInstance(instanceId);
    return instance != nullptr && instance->failed;
}

SceneLoadProgress SceneManager::GetLoadProgress(const SceneInstanceId instanceId) const noexcept {
    SceneLoadProgress progress{};
    const LoadedSceneInstance* instance = FindInstance(instanceId);
    if (instance == nullptr) {
        return progress;
    }
    progress.pendingComponents = instance->pendingComponents.GetSize();
    progress.outstandingAssetJobs = world.Assets().Loader().GetOutstandingLoadCount();
    progress.ready = instance->ready && !instance->failed;
    progress.failed = instance->failed;
    if (progress.ready) {
        progress.normalized = 1.0F;
    } else if (progress.failed) {
        progress.normalized = 0.0F;
    } else {
        const std::size_t pending = progress.pendingComponents + progress.outstandingAssetJobs;
        if (pending == 0) {
            progress.normalized = 0.85F;
        } else {
            progress.normalized = std::clamp(1.0F / (1.0F + static_cast<float>(pending)), 0.05F, 0.9F);
        }
    }
    return progress;
}

void SceneManager::UnloadScene(const SceneInstanceId instanceId) {
    if (instanceId == kInvalidSceneInstanceId) {
        return;
    }
    LoadedSceneInstance* instance = FindInstance(instanceId);
    if (instance == nullptr) {
        return;
    }
    assetLedger.ReleaseInstance(world, instanceId);
    Array<GameObject*> roots = instance->rootObjects;
    for (std::size_t i = 0; i < roots.GetSize(); ++i) {
        if (roots[i] != nullptr) {
            world.DestroyGameObject(roots[i]);
        }
    }
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        if (instances[i].id == instanceId) {
            instances.RemoveAt(i);
            break;
        }
    }
}

void SceneManager::UnloadAllScenes() {
    while (!instances.IsEmpty()) {
        const SceneInstanceId id = instances.GetLast().id;
        UnloadScene(id);
    }
}

SceneInstanceId SceneManager::FindSceneByName(const char* name) const noexcept {
    if (name == nullptr || name[0] == '\0') {
        return kInvalidSceneInstanceId;
    }
    const Utf8String wanted{name};
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        if (instances[i].name == wanted) {
            return instances[i].id;
        }
    }
    return kInvalidSceneInstanceId;
}

const Utf8String* SceneManager::TryGetSceneName(const SceneInstanceId instanceId) const noexcept {
    const LoadedSceneInstance* instance = FindInstance(instanceId);
    return instance != nullptr ? &instance->name : nullptr;
}

const Utf8String* SceneManager::TryGetScenePath(const SceneInstanceId instanceId) const noexcept {
    const LoadedSceneInstance* instance = FindInstance(instanceId);
    return instance != nullptr ? &instance->filePath : nullptr;
}

void SceneManager::CollectLoadedScenes(Array<SceneInstanceId>& out) const {
    out.Clear();
    out.Reserve(instances.GetSize());
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        out.PushBack(instances[i].id);
    }
}

std::size_t SceneManager::CollectSceneRoots(const SceneInstanceId instanceId, Array<GameObject*>& out) const {
    const std::size_t before = out.GetSize();
    const LoadedSceneInstance* instance = FindInstance(instanceId);
    if (instance == nullptr) {
        return 0;
    }
    for (std::size_t i = 0; i < instance->rootObjects.GetSize(); ++i) {
        if (instance->rootObjects[i] != nullptr) {
            out.PushBack(instance->rootObjects[i]);
        }
    }
    return out.GetSize() - before;
}

SceneInstanceId SceneManager::LoadSceneAtSpawnPoint(
        const char* scenePath,
        const char* spawnPointName,
        SceneSpawnPose* outSpawnPose,
        const SceneLoadOptions& options) {
    const SceneInstanceId id = LoadSceneFromFile(scenePath, options);
    if (id == kInvalidSceneInstanceId) {
        if (outSpawnPose != nullptr) {
            *outSpawnPose = SceneSpawnPose{};
        }
        return kInvalidSceneInstanceId;
    }
    const SceneSpawnPose pose = FindSpawnPoint(world, spawnPointName);
    if (outSpawnPose != nullptr) {
        *outSpawnPose = pose;
    }
    return id;
}

PrefabInstantiateResult SceneManager::InstantiatePrefab(
        const char* prefabPath,
        const PrefabInstantiateOptions& options) {
    return prefabInstantiator.Instantiate(prefabPath, options);
}

}  // namespace Afire
