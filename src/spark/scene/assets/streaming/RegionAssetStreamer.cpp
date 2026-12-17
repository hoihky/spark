#include "spark/scene/assets/streaming/RegionAssetStreamer.hpp"

#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/world/WorldAssets.hpp"

#include <algorithm>

namespace Spark {
namespace {

[[nodiscard]] AssetHandle AcquireByKind(WorldAssets& assets, const CachedAssetKind kind, const char* path) {
    switch (kind) {
        case CachedAssetKind::Mesh:
            return assets.AcquireMesh(path);
        case CachedAssetKind::Texture:
            return assets.AcquireTexture(path);
        case CachedAssetKind::Material:
            return assets.AcquireMaterial(path);
        case CachedAssetKind::Gltf:
            return assets.AcquireGltf(path);
        case CachedAssetKind::GltfScene:
            return assets.AcquireGltf(path);
        case CachedAssetKind::SkinnedGltf:
            return assets.AcquireSkinnedGltf(path);
    }
    return {};
}

[[nodiscard]] bool PathAlreadyPinned(const Array<AssetHandle>& pins, const CachedAssetKind kind, const char* path) {
    if (path == nullptr) {
        return false;
    }
    const Utf8String key(path);
    for (std::size_t i = 0; i < pins.GetSize(); ++i) {
        if (pins[i].IsValid() && pins[i].GetKind() == kind && pins[i].GetKey() == key) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool IsCached(WorldAssets& assets, const CachedAssetKind kind, const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    switch (kind) {
        case CachedAssetKind::Mesh:
            return static_cast<bool>(assets.TryGetMeshByKeyOrPath(path));
        case CachedAssetKind::Texture:
            return static_cast<bool>(assets.TryGetTextureByKeyOrPath(path));
        case CachedAssetKind::Material:
            return assets.TryGetMaterialByKeyOrPath(path) != nullptr;
        case CachedAssetKind::Gltf:
        case CachedAssetKind::GltfScene: {
            GltfAsset unused{};
            return assets.TryGetCachedGltf(path, unused);
        }
        case CachedAssetKind::SkinnedGltf: {
            SkinnedGltfAsset unused{};
            return assets.TryGetCachedSkinnedGltf(path, unused);
        }
    }
    return false;
}

}  // namespace

RegionAssetStreamer::RegionAssetStreamer(GameWorld& worldIn) noexcept : world(worldIn) {}

bool RegionAssetStreamer::BoundsContain(const AxisAlignedBox& box, const Vector3& point) noexcept {
    return point.x >= box.min.x && point.x <= box.max.x && point.y >= box.min.y && point.y <= box.max.y
            && point.z >= box.min.z && point.z <= box.max.z;
}

RegionAssetStreamer::RegionRuntime* RegionAssetStreamer::FindMutable(const WorldRegionId id) noexcept {
    for (std::size_t i = 0; i < regions.GetSize(); ++i) {
        if (regions[i].descriptor.id == id) {
            return &regions[i];
        }
    }
    return nullptr;
}

const RegionAssetStreamer::RegionRuntime* RegionAssetStreamer::FindConst(const WorldRegionId id) const noexcept {
    for (std::size_t i = 0; i < regions.GetSize(); ++i) {
        if (regions[i].descriptor.id == id) {
            return &regions[i];
        }
    }
    return nullptr;
}

bool RegionAssetStreamer::RegisterRegion(const WorldRegionDescriptor& descriptor) {
    if (descriptor.id == kInvalidWorldRegionId) {
        return false;
    }
    if (RegionRuntime* existing = FindMutable(descriptor.id)) {
        if (existing->state == RegionStreamingState::Loading || existing->state == RegionStreamingState::Ready) {
            TearDownPins(*existing);
            CancelPending(*existing);
        }
        existing->descriptor = descriptor;
        existing->state = RegionStreamingState::Unloaded;
        existing->pins.Clear();
        existing->pending.Clear();
        existing->errorMessage = Utf8String{};
        existing->preloadHintsStarted = false;
        return true;
    }
    RegionRuntime created{};
    created.descriptor = descriptor;
    created.state = RegionStreamingState::Unloaded;
    regions.PushBack(MoveTemp(created));
    return true;
}

bool RegionAssetStreamer::HasRegion(const WorldRegionId id) const noexcept {
    return FindConst(id) != nullptr;
}

void RegionAssetStreamer::TearDownPins(RegionRuntime& region) noexcept {
    for (std::size_t i = 0; i < region.pins.GetSize(); ++i) {
        region.pins[i].Reset();
    }
    region.pins.Clear();
}

void RegionAssetStreamer::CancelPending(RegionRuntime& region) noexcept {
    WorldAssets assets = world.Assets();
    for (std::size_t i = 0; i < region.pending.GetSize(); ++i) {
        PendingAsset& pending = region.pending[i];
        if (!pending.requestIssued || pending.path.IsEmpty()) {
            continue;
        }
        const AssetLoadJobKind jobKind = ToAssetLoadJobKind(pending.kind);
        const AssetLoadState state = assets.GetLoadState(pending.path.CStr(), jobKind);
        if (state == AssetLoadState::Queued || state == AssetLoadState::Loading) {
            (void)assets.CancelLoad(pending.path.CStr(), jobKind);
        }
    }
    region.pending.Clear();
}

bool RegionAssetStreamer::DependenciesReady(const RegionRuntime& region) const noexcept {
    for (std::size_t i = 0; i < region.descriptor.dependsOn.GetSize(); ++i) {
        const WorldRegionId depId = region.descriptor.dependsOn[i];
        const RegionRuntime* dep = FindConst(depId);
        if (dep == nullptr || dep->state != RegionStreamingState::Ready) {
            return false;
        }
    }
    return true;
}

void RegionAssetStreamer::IssuePendingRequests(RegionRuntime& region) {
    WorldAssets assets = world.Assets();
    for (std::size_t i = 0; i < region.pending.GetSize(); ++i) {
        PendingAsset& pending = region.pending[i];
        if (pending.requestIssued || pending.path.IsEmpty()) {
            continue;
        }
        // Already in the cache — adopt on Pump without an async job.
        if (IsCached(assets, pending.kind, pending.path.CStr())) {
            continue;
        }
        AssetLoadRequest request{};
        request.path = pending.path.CStr();
        request.kind = ToAssetLoadJobKind(pending.kind);
        request.priority = pending.priority;
        assets.RequestLoad(request);
        pending.requestIssued = true;
    }
}

void RegionAssetStreamer::AdoptReadyAssets(RegionRuntime& region) {
    WorldAssets assets = world.Assets();
    for (std::size_t i = 0; i < region.pending.GetSize();) {
        PendingAsset& pending = region.pending[i];
        if (pending.path.IsEmpty()) {
            region.pending.RemoveAt(i);
            continue;
        }
        if (PathAlreadyPinned(region.pins, pending.kind, pending.path.CStr())) {
            region.pending.RemoveAt(i);
            continue;
        }

        const AssetLoadJobKind jobKind = ToAssetLoadJobKind(pending.kind);
        const AssetLoadState state = assets.GetLoadState(pending.path.CStr(), jobKind);

        if (state == AssetLoadState::Failed || state == AssetLoadState::Cancelled) {
            pending.failed = true;
            if (region.errorMessage.IsEmpty()) {
                Utf8String err = assets.GetLoadError(pending.path.CStr(), jobKind);
                if (err.IsEmpty()) {
                    err = Utf8String("Region asset load failed: ");
                    err.AppendUtf8(pending.path.CStr());
                }
                region.errorMessage = MoveTemp(err);
            }
            region.pending.RemoveAt(i);
            continue;
        }

        if (state == AssetLoadState::Queued || state == AssetLoadState::Loading) {
            ++i;
            continue;
        }

        // Ready, or no async job (sync / already cached): pin through WorldAssets.
        AssetHandle handle = AcquireByKind(assets, pending.kind, pending.path.CStr());
        if (handle) {
            region.pins.PushBack(MoveTemp(handle));
            region.pending.RemoveAt(i);
            continue;
        }

        if (pending.requestIssued && state == AssetLoadState::None) {
            // Decode may still be finishing; wait one more Pump cycle.
            ++i;
            continue;
        }

        pending.failed = true;
        if (region.errorMessage.IsEmpty()) {
            region.errorMessage = Utf8String("Region asset missing after load: ");
            region.errorMessage.AppendUtf8(pending.path.CStr());
        }
        region.pending.RemoveAt(i);
    }
}

bool RegionAssetStreamer::BeginLoadInternal(const WorldRegionId id, const int depth) {
    if (depth > 32) {
        return false;
    }
    RegionRuntime* region = FindMutable(id);
    if (region == nullptr) {
        return false;
    }
    if (region->state == RegionStreamingState::Ready || region->state == RegionStreamingState::Loading) {
        return true;
    }

    for (std::size_t i = 0; i < region->descriptor.dependsOn.GetSize(); ++i) {
        if (!BeginLoadInternal(region->descriptor.dependsOn[i], depth + 1)) {
            region->state = RegionStreamingState::Failed;
            region->errorMessage = Utf8String("Failed to load region dependency");
            return false;
        }
    }

    region->state = RegionStreamingState::Loading;
    region->errorMessage = Utf8String{};
    region->pending.Clear();
    region->pending.Reserve(region->descriptor.assets.GetSize());
    for (std::size_t i = 0; i < region->descriptor.assets.GetSize(); ++i) {
        const RegionAssetEntry& entry = region->descriptor.assets[i];
        if (entry.path.IsEmpty()) {
            continue;
        }
        PendingAsset pending{};
        pending.path = entry.path;
        pending.kind = entry.kind;
        pending.priority = entry.priority;
        if (pending.priority == AssetLoadPriority::Normal
                && region->descriptor.defaultPriority != AssetLoadPriority::Normal) {
            pending.priority = region->descriptor.defaultPriority;
        }
        region->pending.PushBack(MoveTemp(pending));
    }

    IssuePendingRequests(*region);

    if (!region->preloadHintsStarted) {
        region->preloadHintsStarted = true;
        for (std::size_t i = 0; i < region->descriptor.preloadHints.GetSize(); ++i) {
            (void)BeginLoadInternal(region->descriptor.preloadHints[i], depth + 1);
        }
    }
    return true;
}

bool RegionAssetStreamer::LoadRegion(const WorldRegionId id) {
    return BeginLoadInternal(id, 0);
}

bool RegionAssetStreamer::UnloadRegion(const WorldRegionId id) {
    RegionRuntime* region = FindMutable(id);
    if (region == nullptr) {
        return false;
    }
    if (region->state == RegionStreamingState::Unloaded) {
        return true;
    }
    region->state = RegionStreamingState::Unloading;
    CancelPending(*region);
    TearDownPins(*region);
    region->preloadHintsStarted = false;
    region->errorMessage = Utf8String{};
    region->state = RegionStreamingState::Unloaded;
    return true;
}

void RegionAssetStreamer::Pump() {
    world.Assets().Pump();

    for (std::size_t i = 0; i < regions.GetSize(); ++i) {
        RegionRuntime& region = regions[i];
        if (region.state != RegionStreamingState::Loading) {
            continue;
        }
        IssuePendingRequests(region);
        AdoptReadyAssets(region);

        if (!region.pending.IsEmpty()) {
            continue;
        }
        if (!region.errorMessage.IsEmpty()) {
            region.state = RegionStreamingState::Failed;
            TearDownPins(region);
            continue;
        }
        if (!DependenciesReady(region)) {
            continue;
        }
        region.state = RegionStreamingState::Ready;
    }
}

RegionStreamingState RegionAssetStreamer::GetRegionState(const WorldRegionId id) const noexcept {
    const RegionRuntime* region = FindConst(id);
    return region != nullptr ? region->state : RegionStreamingState::Unloaded;
}

bool RegionAssetStreamer::IsRegionReady(const WorldRegionId id) const noexcept {
    return GetRegionState(id) == RegionStreamingState::Ready;
}

Utf8String RegionAssetStreamer::GetRegionError(const WorldRegionId id) const {
    const RegionRuntime* region = FindConst(id);
    return region != nullptr ? region->errorMessage : Utf8String{};
}

bool RegionAssetStreamer::RegionContainsPoint(const WorldRegionId id, const Vector3& worldPoint) const noexcept {
    const RegionRuntime* region = FindConst(id);
    if (region == nullptr) {
        return false;
    }
    return BoundsContain(region->descriptor.bounds, worldPoint);
}

void RegionAssetStreamer::CollectRegionsContaining(const Vector3& worldPoint, Array<WorldRegionId>& out) const {
    out.Clear();
    for (std::size_t i = 0; i < regions.GetSize(); ++i) {
        if (BoundsContain(regions[i].descriptor.bounds, worldPoint)) {
            out.PushBack(regions[i].descriptor.id);
        }
    }
}

std::size_t RegionAssetStreamer::GetRegisteredRegionCount() const noexcept {
    return regions.GetSize();
}

WorldRegionId RegionAssetStreamer::GetRegionIdAt(const std::size_t index) const noexcept {
    if (index >= regions.GetSize()) {
        return kInvalidWorldRegionId;
    }
    return regions[index].descriptor.id;
}

std::size_t RegionAssetStreamer::GetPinnedHandleCount(const WorldRegionId id) const noexcept {
    const RegionRuntime* region = FindConst(id);
    return region != nullptr ? region->pins.GetSize() : 0u;
}

}  // namespace Spark
