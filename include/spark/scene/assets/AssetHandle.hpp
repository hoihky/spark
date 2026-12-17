#pragma once

#include "spark/core/SharedPtr.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/scene/assets/CachedAssetKind.hpp"

namespace Spark {

class GameWorldAssetCache;
struct AssetCacheLifetimeToken;

/**
 * RAII retain for one cache entry (path / key + kind).
 * Copying bumps the cache retain count; destruction / Reset releases.
 * Does not keep a <c>SharedPtr</c> to the payload — resolve through the cache while retained.
 *
 * Ownership: handles must not outlive the owning <c>GameWorld</c> / asset cache. After the
 * cache is destroyed (or <c>ExpireLifetime</c>), the handle becomes inert: <c>IsValid</c> is
 * false and release is a no-op (debug builds assert if retain/release is attempted against
 * a dead cache pointer without an expired lifetime token).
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

    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] explicit operator bool() const noexcept { return IsValid(); }

    [[nodiscard]] CachedAssetKind GetKind() const noexcept { return kind; }
    [[nodiscard]] const Utf8String& GetKey() const noexcept { return key; }
    [[nodiscard]] GameWorldAssetCache* GetCache() const noexcept;

private:
    AssetHandle(
            GameWorldAssetCache& cacheIn,
            CachedAssetKind kindIn,
            Utf8String keyIn,
            bool alreadyRetained);

    void Retain() noexcept;
    void ReleaseHeld() noexcept;

    GameWorldAssetCache* cache = nullptr;
    WeakPtr<AssetCacheLifetimeToken> lifetime{};
    CachedAssetKind kind = CachedAssetKind::Mesh;
    Utf8String key{};
    bool held = false;
};

}  // namespace Spark
