#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/scene/assets/CachedAssetKind.hpp"

namespace Spark {

class GameWorldAssetCache;

/**
 * RAII retain for one cache entry (path / key + kind).
 * Copying bumps the cache retain count; destruction / Reset releases.
 * Does not keep a <c>SharedPtr</c> to the payload — resolve through the cache while retained.
 *
 * Handles must not outlive the owning <c>GameWorld</c> / asset cache.
 */
class AssetHandle {
public:
    AssetHandle() noexcept = default;
    ~AssetHandle();

    AssetHandle(const AssetHandle& other);
    AssetHandle& operator=(const AssetHandle& other);
    AssetHandle(AssetHandle&& other) noexcept;
    AssetHandle& operator=(AssetHandle&& other) noexcept;

    /** Bumps retain count and returns a handle that owns that retain. */
    [[nodiscard]] static AssetHandle Acquire(
            GameWorldAssetCache& cache,
            CachedAssetKind kind,
            const char* key);

    /**
     * Takes ownership of an existing retain without bumping again
     * (e.g. the initial pin created by <c>LoadMesh</c> / <c>RegisterMesh</c>).
     */
    [[nodiscard]] static AssetHandle Adopt(
            GameWorldAssetCache& cache,
            CachedAssetKind kind,
            const char* key);

    void Reset() noexcept;

    [[nodiscard]] bool IsValid() const noexcept { return cache != nullptr && !key.IsEmpty() && held; }
    [[nodiscard]] explicit operator bool() const noexcept { return IsValid(); }

    [[nodiscard]] CachedAssetKind GetKind() const noexcept { return kind; }
    [[nodiscard]] const Utf8String& GetKey() const noexcept { return key; }
    [[nodiscard]] GameWorldAssetCache* GetCache() const noexcept { return cache; }

private:
    AssetHandle(GameWorldAssetCache& cacheIn, CachedAssetKind kindIn, Utf8String keyIn, bool alreadyRetained);

    void Retain() noexcept;
    void ReleaseHeld() noexcept;

    GameWorldAssetCache* cache = nullptr;
    CachedAssetKind kind = CachedAssetKind::Mesh;
    Utf8String key{};
    bool held = false;
};

}  // namespace Spark
