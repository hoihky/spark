#pragma once

#include "afire/core/Utf8String.hpp"

#include <cstdint>

namespace Afire {

enum class AssetLoadJobKind : std::uint8_t {
    Gltf,
    SkinnedGltf,
    Texture,
    MeshObj,
    Material,
};

enum class AssetLoadState : std::uint8_t {
    None,
    Queued,
    Loading,
    Ready,
    Failed,
    /** Job was cancelled while queued, or discarded after decode because cancel was requested. */
    Cancelled,
};

/**
 * Scheduling priority for async asset jobs (higher runs sooner).
 * Re-requesting an already-queued path with a higher priority promotes it.
 */
enum class AssetLoadPriority : std::int8_t {
    Low = -1,
    Normal = 0,
    High = 1,
    Critical = 2,
};

/** Completion notification for one async asset job (dispatched on the main thread from <c>Pump</c>). */
struct AssetLoadEvent {
    Utf8String path;
    AssetLoadJobKind kind = AssetLoadJobKind::Gltf;
    AssetLoadState state = AssetLoadState::None;
    Utf8String errorMessage;

    [[nodiscard]] bool Succeeded() const noexcept { return state == AssetLoadState::Ready; }
    [[nodiscard]] bool Failed() const noexcept { return state == AssetLoadState::Failed; }
    [[nodiscard]] bool WasCancelled() const noexcept { return state == AssetLoadState::Cancelled; }
};

using AssetLoadCallbackFn = void (*)(const AssetLoadEvent& event, void* userData);

/** Lightweight callback binding (no heap allocation). */
struct AssetLoadCallback {
    AssetLoadCallbackFn fn = nullptr;
    void* userData = nullptr;

    [[nodiscard]] bool IsBound() const noexcept { return fn != nullptr; }

    void Invoke(const AssetLoadEvent& event) const noexcept {
        if (fn != nullptr) {
            fn(event, userData);
        }
    }
};

/** Options for <c>GameWorldAssetLoader::RequestLoad</c> / <c>WorldAssets::RequestLoad</c>. */
struct AssetLoadRequest {
    const char* path = nullptr;
    AssetLoadJobKind kind = AssetLoadJobKind::Gltf;
    AssetLoadPriority priority = AssetLoadPriority::Normal;
    AssetLoadCallback callback{};
};

/** Optional global observer for loading screens / telemetry. Not owned by the loader. */
class IAssetLoadListener {
public:
    virtual ~IAssetLoadListener() = default;
    virtual void OnAssetLoadCompleted(const AssetLoadEvent& event) = 0;
};

}  // namespace Afire
