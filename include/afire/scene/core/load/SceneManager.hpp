#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/HashMap.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/assets/GameWorldAssetLoader.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/core/spawn/SceneSpawn.hpp"
#include "afire/scene/level/SceneLoadProgress.hpp"
#include "afire/scene/level/SceneInstanceAssetLedger.hpp"
#include "afire/scene/prefab/PrefabInstantiator.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"

namespace Afire {

class GameWorld;

/** Options for SceneManager::LoadScene / BeginLoadSceneAsync. */
struct SceneLoadOptions {
    /** Base directory for relative mesh/texture paths in the file. */
    const char* assetsRoot = nullptr;
    /** When false, unloads all other scene instances before applying. */
    bool additive = true;
    /** Logical name stored in v4 header and instance record. */
    Utf8String sceneName;
};

/**
 * Runtime additive scene loading/unloading on a single GameWorld.
 * Call Pump each frame from OnUpdate while scenes are loading.
 */
class SceneManager {
public:
    explicit SceneManager(GameWorld& world);

    SceneManager(const SceneManager&) = delete;
    SceneManager& operator=(const SceneManager&) = delete;

    [[nodiscard]] GameWorld& GetWorld() noexcept { return world; }
    [[nodiscard]] GameWorldAssetLoader& GetAssetLoader() noexcept { return world.Assets().Loader(); }

    /**
     * Reads the scene file and instantiates entities. Asset decode runs on a worker thread;
     * this call pumps until all deferred components are restored or failure.
     */
    [[nodiscard]] SceneInstanceId LoadSceneFromFile(const char* path, const SceneLoadOptions& options = {});

    /**
     * Starts a load: entities + transforms are created immediately; mesh/texture components
     * finish when assets become ready. Poll with Pump / IsSceneReady.
     */
    [[nodiscard]] SceneInstanceId BeginLoadSceneAsync(const char* path, const SceneLoadOptions& options = {});

    /** Same as file overload but avoids re-reading when the document is already in memory. */
    [[nodiscard]] SceneInstanceId BeginLoadSceneAsync(
            const SceneDocument& document,
            const char* path,
            const SceneLoadOptions& options = {});

    /** Finishes in-flight asset loads and deferred component restores. */
    void Pump();

    [[nodiscard]] bool IsSceneReady(SceneInstanceId instanceId) const noexcept;
    [[nodiscard]] bool HasSceneFailed(SceneInstanceId instanceId) const noexcept;
    [[nodiscard]] SceneLoadProgress GetLoadProgress(SceneInstanceId instanceId) const noexcept;

    void UnloadScene(SceneInstanceId instanceId);
    void UnloadAllScenes();

    [[nodiscard]] std::size_t GetLoadedSceneCount() const noexcept { return instances.GetSize(); }

    /** Named scene registry: first loaded instance whose logical name matches (case-sensitive). */
    [[nodiscard]] SceneInstanceId FindSceneByName(const char* name) const noexcept;

    [[nodiscard]] const Utf8String* TryGetSceneName(SceneInstanceId instanceId) const noexcept;
    [[nodiscard]] const Utf8String* TryGetScenePath(SceneInstanceId instanceId) const noexcept;

    /** Appends all loaded instance ids (order = load order). */
    void CollectLoadedScenes(Array<SceneInstanceId>& out) const;

    /** Appends root objects for a loaded instance. Returns number appended. */
    [[nodiscard]] std::size_t CollectSceneRoots(SceneInstanceId instanceId, Array<GameObject*>& out) const;

    /**
     * Loads a scene file and returns the pose of the named <c>SpawnPointComponent</c>.
     * When <c>spawnPointName</c> is null or empty, the first spawn point in the scene is used.
     */
    [[nodiscard]] SceneInstanceId LoadSceneAtSpawnPoint(
            const char* scenePath,
            const char* spawnPointName,
            SceneSpawnPose* outSpawnPose,
            const SceneLoadOptions& options = {});

    /** Convenience wrapper around <c>PrefabInstantiator::Instantiate</c>. */
    [[nodiscard]] PrefabInstantiateResult InstantiatePrefab(
            const char* prefabPath,
            const PrefabInstantiateOptions& options = {});

private:
    struct PendingComponentRestore {
        GameObject* object = nullptr;
        ComponentRecord record;
    };

    struct LoadedSceneInstance {
        SceneInstanceId id = kInvalidSceneInstanceId;
        Utf8String filePath;
        Utf8String name;
        bool ready = false;
        bool failed = false;
        Array<GameObject*> rootObjects;
        Array<PendingComponentRestore> pendingComponents;
        SceneLoadOptions options;
        Utf8String ownedAssetsRoot;
    };

    [[nodiscard]] SceneInstanceId AllocateInstanceId() noexcept { return nextInstanceId++; }

    [[nodiscard]] SceneInstanceId BeginLoadSceneInternal(const SceneDocument& document, const char* path, const SceneLoadOptions& options);

    void TagSubtreeSceneInstance(GameObject* root, SceneInstanceId id) noexcept;
    void ApplyDocumentInstance(
            const SceneDocument& document,
            LoadedSceneInstance& instance,
            const SceneLoadOptions& options);
    void RetryPendingComponents(LoadedSceneInstance& instance);
    [[nodiscard]] LoadedSceneInstance* FindInstance(SceneInstanceId id) noexcept;
    [[nodiscard]] const LoadedSceneInstance* FindInstance(SceneInstanceId id) const noexcept;
    void FinalizeInstanceReadyState(LoadedSceneInstance& instance);

    static void OnDeferredComponentStatic(GameObject* object, const ComponentRecord& record, void* userData);

    GameWorld& world;
    PrefabInstantiator prefabInstantiator;
    SceneInstanceAssetLedger assetLedger;
    SceneInstanceId nextInstanceId = 1;
    Array<LoadedSceneInstance> instances;
};

}  // namespace Afire
