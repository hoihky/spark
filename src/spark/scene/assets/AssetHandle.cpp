#include "spark/scene/assets/AssetHandle.hpp"

#include "spark/scene/assets/GameWorldAssetCache.hpp"

namespace Spark {

AssetHandle::AssetHandle(
        GameWorldAssetCache& cacheIn,
        const CachedAssetKind kindIn,
        Utf8String keyIn,
        const bool alreadyRetained)
    : cache(&cacheIn)
    , kind(kindIn)
    , key(MoveTemp(keyIn))
    , held(alreadyRetained) {}

AssetHandle::~AssetHandle() {
    ReleaseHeld();
}

AssetHandle::AssetHandle(const AssetHandle& other)
    : cache(other.cache)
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
    if (key == nullptr || key[0] == '\0') {
        return {};
    }
    cache.RetainAsset(kind, key);
    return AssetHandle{cache, kind, Utf8String(key), true};
}

AssetHandle AssetHandle::Adopt(
        GameWorldAssetCache& cache,
        const CachedAssetKind kind,
        const char* key) {
    if (key == nullptr || key[0] == '\0') {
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
    key = Utf8String{};
    held = false;
}

void AssetHandle::Retain() noexcept {
    if (cache == nullptr || key.IsEmpty()) {
        return;
    }
    cache->RetainAsset(kind, key.CStr());
    held = true;
}

void AssetHandle::ReleaseHeld() noexcept {
    if (!held || cache == nullptr || key.IsEmpty()) {
        held = false;
        return;
    }
    cache->ReleaseAsset(kind, key.CStr());
    held = false;
}

}  // namespace Spark
