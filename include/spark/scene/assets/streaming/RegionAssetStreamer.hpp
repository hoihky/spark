#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/scene/assets/AssetHandle.hpp"
#include "spark/scene/assets/streaming/IAssetStreamer.hpp"

namespace Spark {

class GameWorld;

/**
 * Default <c>IAssetStreamer</c>: pins region assets with <c>AssetHandle</c>, loads via
 * <c>WorldAssets::RequestLoad</c>, and tears down with cancel + handle release (OPEN_WORLD B3).
 *
 * Does not own a parallel cache. Main-thread only (same rule as <c>GameWorld</c>).
 */
class RegionAssetStreamer final : public IAssetStreamer {
public:
    explicit RegionAssetStreamer(GameWorld& world) noexcept;

    RegionAssetStreamer(const RegionAssetStreamer&) = delete;
    RegionAssetStreamer& operator=(const RegionAssetStreamer&) = delete;

    bool RegisterRegion(const WorldRegionDescriptor& descriptor) override;
    [[nodiscard]] bool HasRegion(WorldRegionId id) const noexcept override;

    bool LoadRegion(WorldRegionId id) override;
    bool UnloadRegion(WorldRegionId id) override;
    void Pump() override;

    [[nodiscard]] RegionStreamingState GetRegionState(WorldRegionId id) const noexcept override;
    [[nodiscard]] bool IsRegionReady(WorldRegionId id) const noexcept override;
    [[nodiscard]] Utf8String GetRegionError(WorldRegionId id) const override;

    [[nodiscard]] bool RegionContainsPoint(WorldRegionId id, const Vector3& worldPoint) const noexcept override;
    void CollectRegionsContaining(const Vector3& worldPoint, Array<WorldRegionId>& out) const override;

    [[nodiscard]] std::size_t GetRegisteredRegionCount() const noexcept override;
    [[nodiscard]] WorldRegionId GetRegionIdAt(std::size_t index) const noexcept override;

    /** Number of <c>AssetHandle</c>s currently held for a Ready / Loading region. */
    [[nodiscard]] std::size_t GetPinnedHandleCount(WorldRegionId id) const noexcept;

private:
    struct PendingAsset {
        Utf8String path{};
        CachedAssetKind kind = CachedAssetKind::Gltf;
        AssetLoadPriority priority = AssetLoadPriority::Normal;
        bool requestIssued = false;
        bool failed = false;
    };

    struct RegionRuntime {
        WorldRegionDescriptor descriptor{};
        RegionStreamingState state = RegionStreamingState::Unloaded;
        Array<AssetHandle> pins{};
        Array<PendingAsset> pending{};
        Utf8String errorMessage{};
        bool preloadHintsStarted = false;
    };

    [[nodiscard]] RegionRuntime* FindMutable(WorldRegionId id) noexcept;
    [[nodiscard]] const RegionRuntime* FindConst(WorldRegionId id) const noexcept;

    bool BeginLoadInternal(WorldRegionId id, int depth);
    void TearDownPins(RegionRuntime& region) noexcept;
    void CancelPending(RegionRuntime& region) noexcept;
    void IssuePendingRequests(RegionRuntime& region);
    void AdoptReadyAssets(RegionRuntime& region);
    [[nodiscard]] bool DependenciesReady(const RegionRuntime& region) const noexcept;
    [[nodiscard]] static bool BoundsContain(const AxisAlignedBox& box, const Vector3& point) noexcept;

    GameWorld& world;
    Array<RegionRuntime> regions{};
};

}  // namespace Spark
