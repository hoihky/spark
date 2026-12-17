#include "spark/scene/assets/AssetHandle.hpp"

#include "spark/scene/assets/GameWorldAssetCache.hpp"

#include <cassert>

namespace Spark {

AssetHandle::AssetHandle(
        GameWorldAssetCache& cacheIn,
        const CachedAssetKind kindIn,
        Utf8String keyIn,
        const bool alreadyRetained)
    : cache(&cacheIn)
    , lifetime(cacheIn.GetLifetimeToken())
    , kind(kindIn)
    , key(MoveTemp(keyIn))
    , held(alreadyRetained) {}

AssetHandle::~AssetHandle() {
    ReleaseHeld();
}

AssetHandle::AssetHandle(const AssetHandle& other)
    : cache(other.cache)
    , lifetime(other.lifetime)
    , kind(other.kind)
    , key(other.key)
    , held(false) {
    if (other.held) {
        Retain();
    }
}

AssetHandle& AssetHandle::operator=(const AssetHandle& other) {
    if (this == &other) {
        return *this;
    }
    ReleaseHeld();
    cache = other.cache;
    lifetime = other.lifetime;
    kind = other.kind;
    key = other.key;
    held = false;
    if (other.held) {
        Retain();
    }
    return *this;
}

AssetHandle::AssetHandle(AssetHandle&& other) noexcept
    : cache(other.cache)
    , lifetime(MoveTemp(other.lifetime))
    , kind(other.kind)
    , key(MoveTemp(other.key))
    , held(other.held) {
    other.cache = nullptr;
    other.held = false;
}

AssetHandle& AssetHandle::operator=(AssetHandle&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    ReleaseHeld();
    cache = other.cache;
    lifetime = MoveTemp(other.lifetime);
    kind = other.kind;
    key = MoveTemp(other.key);
    held = other.held;
    other.cache = nullptr;
    other.held = false;
    return *this;
}

AssetHandle AssetHandle::Acquire(
        GameWorldAssetCache& cache,
        const CachedAssetKind kind,
        const char* key) {
    if (key == nullptr || key[0] == '\0' || !cache.IsAlive()) {
        return {};
    }
    cache.RetainAsset(kind, key);
    return AssetHandle{cache, kind, Utf8String(key), true};
}

AssetHandle AssetHandle::Adopt(
        GameWorldAssetCache& cache,
        const CachedAssetKind kind,
        const char* key) {
    if (key == nullptr || key[0] == '\0' || !cache.IsAlive()) {
        return {};
    }
    if (cache.GetAssetRetainCount(kind, key) == 0U) {
        return {};
    }
    return AssetHandle{cache, kind, Utf8String(key), true};
}

void AssetHandle::Reset() noexcept {
    ReleaseHeld();
    cache = nullptr;
    lifetime.Reset();
    key = Utf8String{};
    held = false;
}

bool AssetHandle::IsValid() const noexcept {
    return held && !key.IsEmpty() && cache != nullptr && !lifetime.Expired();
}

GameWorldAssetCache* AssetHandle::GetCache() const noexcept {
    return IsValid() ? cache : nullptr;
}

void AssetHandle::Retain() noexcept {
    if (cache == nullptr || key.IsEmpty()) {
        return;
    }
    if (lifetime.Expired()) {
        assert(false && "AssetHandle::Retain after GameWorld / asset cache destroy");
        cache = nullptr;
        held = false;
        return;
    }
    cache->RetainAsset(kind, key.CStr());
    held = true;
}

void AssetHandle::ReleaseHeld() noexcept {
    if (!held) {
        return;
    }
    held = false;
    if (cache == nullptr || key.IsEmpty()) {
        return;
    }
    if (lifetime.Expired()) {
        // Cache already destroyed — retain accounting is gone; do not touch cache*.
        cache = nullptr;
        return;
    }
    cache->ReleaseAsset(kind, key.CStr());
}

}  // namespace Spark
