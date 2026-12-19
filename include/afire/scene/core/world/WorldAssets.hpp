#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/assets/AssetHandle.hpp"
#include "afire/scene/assets/AssetLoadEvents.hpp"
#include "afire/scene/assets/CachedAssetKind.hpp"
#include "afire/scene/assets/GameWorldAssetCache.hpp"
#include "afire/scene/core/world/WorldView.hpp"
#include "afire/scene/vfx/VfxAsset.hpp"

namespace Afire {

class GameWorld;
class GameWorldAssetLoader;
class Mesh;
class Texture2D;
class RenderTexture;
struct GltfAsset;
struct GltfSceneDocument;
class MaterialAsset;
struct SkinnedGltfAsset;

/**
 * Asset cache + async I/O surface for one world.
 * Main-thread only: sync loads, retain/release, Pump, and RequestLoad enrollment.
 * Prefer <c>TryLoad*</c> when you need failure reasons; <c>GetLoadError</c> covers both
 * sync and async failures for a path.
 */
class WorldAssets final : public WorldView {
public:
    using WorldView::WorldView;

    [[nodiscard]] GameWorldAssetCache& Cache() noexcept;
    [[nodiscard]] const GameWorldAssetCache& Cache() const noexcept;

    [[nodiscard]] GameWorldAssetLoader& Loader() noexcept;
    [[nodiscard]] const GameWorldAssetLoader& Loader() const noexcept;

    void Pump();
    [[nodiscard]] std::size_t PendingLoadCount() const noexcept;
    [[nodiscard]] std::size_t OutstandingLoadCount() const noexcept;

    [[nodiscard]] SharedPtr<Mesh> LoadMesh(const char* path);
    [[nodiscard]] AssetLoadOutcome<SharedPtr<Mesh>> TryLoadMesh(const char* path);
    [[nodiscard]] GltfAsset LoadGltf(const char* path);
    [[nodiscard]] AssetLoadOutcome<GltfAsset> TryLoadGltf(const char* path);
    [[nodiscard]] GltfSceneDocument LoadGltfScene(const char* path);
    [[nodiscard]] AssetLoadOutcome<GltfSceneDocument> TryLoadGltfScene(const char* path);

    void RequestGltf(const char* path);
    void RequestSkinnedGltf(const char* path);
    void RequestMaterial(const char* path);
    void RequestTexture(const char* path);
    void RequestMeshObj(const char* path);

    /** Async load with priority + optional callback (see <c>AssetLoadRequest</c>). */
    void RequestLoad(const AssetLoadRequest& request);
    bool CancelLoad(const char* path, AssetLoadJobKind kind);
    void CancelAllQueuedLoads();

    void OnGltfReady(const char* path, AssetLoadCallback callback);
    void OnSkinnedGltfReady(const char* path, AssetLoadCallback callback);
    void OnTextureReady(const char* path, AssetLoadCallback callback);
    void OnMaterialReady(const char* path, AssetLoadCallback callback);
    void OnAssetReady(const char* path, AssetLoadJobKind kind, AssetLoadCallback callback);

    void SetLoadListener(IAssetLoadListener* listener) noexcept;
    [[nodiscard]] IAssetLoadListener* GetLoadListener() const noexcept;

    void InvalidateLoadState(const char* path, AssetLoadJobKind kind);

    [[nodiscard]] bool IsGltfReady(const char* path) const;
    [[nodiscard]] bool IsSkinnedGltfReady(const char* path) const;
    [[nodiscard]] bool IsMaterialReady(const char* path) const;
    [[nodiscard]] AssetLoadState GetLoadState(const char* path, AssetLoadJobKind kind) const;
    /**
     * Async loader error first; if empty, last synchronous <c>TryLoad*</c> failure for
     * <c>path</c> (same path string used at load time).
     */
    [[nodiscard]] Utf8String GetLoadError(const char* path, AssetLoadJobKind kind) const;

    void RegisterGltf(const GltfAsset& asset, const char* cacheKey);
    [[nodiscard]] SkinnedGltfAsset LoadSkinnedGltf(const char* path);
    [[nodiscard]] AssetLoadOutcome<SkinnedGltfAsset> TryLoadSkinnedGltf(const char* path);
    void RegisterSkinnedGltf(const SkinnedGltfAsset& asset, const char* cacheKey);

    [[nodiscard]] SharedPtr<Texture2D> LoadTexture(const char* path);
    [[nodiscard]] AssetLoadOutcome<SharedPtr<Texture2D>> TryLoadTexture(const char* path);

    SharedPtr<Mesh> RegisterMesh(const SharedPtr<Mesh>& mesh, const char* cacheKey = nullptr);
    SharedPtr<Texture2D> RegisterTexture(const SharedPtr<Texture2D>& texture, const char* cacheKey = nullptr);
    SharedPtr<RenderTexture> RegisterRenderTexture(const SharedPtr<RenderTexture>& texture, const char* cacheKey = nullptr);

    [[nodiscard]] SharedPtr<Mesh> TryGetMeshByKeyOrPath(const char* keyOrPath) const;
    [[nodiscard]] SharedPtr<Texture2D> TryGetTextureByKeyOrPath(const char* keyOrPath) const;
    [[nodiscard]] SharedPtr<RenderTexture> TryGetRenderTextureByKey(const char* cacheKey) const;

    [[nodiscard]] bool TryGetCachedSkinnedGltf(const char* path, SkinnedGltfAsset& out) const;
    [[nodiscard]] bool TryGetCachedGltf(const char* path, GltfAsset& out) const;

    [[nodiscard]] bool AwaitGltf(const char* path, GltfAsset& out);
    [[nodiscard]] bool AwaitSkinnedGltf(const char* path, SkinnedGltfAsset& out);

    [[nodiscard]] bool TryGetAxisAlignedBoundsForKeyOrPath(const char* keyOrPath, Vector3& outMin, Vector3& outMax) const;

    [[nodiscard]] MaterialAsset LoadMaterial(const char* path);
    [[nodiscard]] AssetLoadOutcome<MaterialAsset> TryLoadMaterial(const char* path);
    void RegisterMaterial(const MaterialAsset& material, const char* cacheKey);
    [[nodiscard]] const MaterialAsset* TryGetMaterialByKeyOrPath(const char* keyOrPath) const;
    [[nodiscard]] bool SaveMaterialAsset(
            const char* path,
            const MaterialAsset& material,
            const char* relativeToDir = nullptr,
            const GameWorldAssetCache* textureKeys = nullptr);

    [[nodiscard]] VfxAsset LoadVfx(const char* path);
    [[nodiscard]] AssetLoadOutcome<VfxAsset> TryLoadVfx(const char* path);
    void RegisterVfx(const VfxAsset& asset, const char* cacheKey);
    [[nodiscard]] const VfxAsset* TryGetVfxByKeyOrPath(const char* keyOrPath) const;

    void RetainAsset(CachedAssetKind kind, const char* key);
    bool ReleaseAsset(CachedAssetKind kind, const char* key);
    [[nodiscard]] std::uint32_t GetAssetRetainCount(CachedAssetKind kind, const char* key) const;

    /** Convenience release helpers (evict when retain count reaches zero). */
    bool ReleaseMesh(const char* keyOrPath);
    bool ReleaseTexture(const char* keyOrPath);
    bool ReleaseMaterial(const char* keyOrPath);
    bool ReleaseGltf(const char* keyOrPath);
    bool ReleaseSkinnedGltf(const char* keyOrPath);

    /**
     * Ensures the asset is cached, then returns an <c>AssetHandle</c> that holds one retain.
     * Dropping the handle releases that retain (may evict if no other retains remain).
     */
    [[nodiscard]] AssetHandle AcquireMesh(const char* keyOrPath);
    [[nodiscard]] AssetHandle AcquireTexture(const char* keyOrPath);
    [[nodiscard]] AssetHandle AcquireMaterial(const char* keyOrPath);
    [[nodiscard]] AssetHandle AcquireGltf(const char* keyOrPath);
    [[nodiscard]] AssetHandle AcquireSkinnedGltf(const char* keyOrPath);
    [[nodiscard]] AssetHandle HoldAsset(CachedAssetKind kind, const char* key);

    [[nodiscard]] bool BuildTextureAtlas(const char* atlasKey, const char* const* textureKeys, std::size_t count);
    [[nodiscard]] bool TryAutoPackTextureIntoAtlas(const char* atlasGroupKey, const SharedPtr<Texture2D>& texture);
    void FinalizePendingAutoPackAtlas(const char* atlasGroupKey);
};

}  // namespace Afire
