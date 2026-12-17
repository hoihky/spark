#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/assets/streaming/WorldRegionDescriptor.hpp"
#include "spark/scene/assets/streaming/WorldRegionId.hpp"

namespace Spark {

/** Lifecycle of one registered streaming region (OPEN_WORLD B3). */
enum class RegionStreamingState : std::uint8_t {
    Unloaded = 0,
    Loading = 1,
    Ready = 2,
    Unloading = 3,
    Failed = 4,
};

/**
 * Region-based asset streaming on top of <c>AssetHandle</c> retain / async <c>RequestLoad</c>.
 * Implementations must not invent a second cache — pins go through <c>WorldAssets</c>.
 */
class IAssetStreamer {
public:
    virtual ~IAssetStreamer() = default;

    /** Registers or replaces a region descriptor. Returns false when <c>id</c> is invalid. */
    virtual bool RegisterRegion(const WorldRegionDescriptor& descriptor) = 0;

    [[nodiscard]] virtual bool HasRegion(WorldRegionId id) const noexcept = 0;

    /**
     * Begins (or continues) loading the region: async requests + retains via <c>AssetHandle</c>.
     * Dependencies listed in the descriptor are started first. Call <c>Pump</c> until Ready.
     */
    virtual bool LoadRegion(WorldRegionId id) = 0;

    /**
     * Cancels outstanding loads for the region, releases all region <c>AssetHandle</c>s
     * (CPU cache eviction when retain hits zero), and marks the region Unloaded.
     */
    virtual bool UnloadRegion(WorldRegionId id) = 0;

    /** Advances async loads and adopts ready assets into region handles. Main-thread only. */
    virtual void Pump() = 0;

    [[nodiscard]] virtual RegionStreamingState GetRegionState(WorldRegionId id) const noexcept = 0;
    [[nodiscard]] virtual bool IsRegionReady(WorldRegionId id) const noexcept = 0;
    [[nodiscard]] virtual Utf8String GetRegionError(WorldRegionId id) const = 0;

    [[nodiscard]] virtual bool RegionContainsPoint(WorldRegionId id, const Vector3& worldPoint) const noexcept = 0;
    virtual void CollectRegionsContaining(const Vector3& worldPoint, Array<WorldRegionId>& out) const = 0;

    [[nodiscard]] virtual std::size_t GetRegisteredRegionCount() const noexcept = 0;
    [[nodiscard]] virtual WorldRegionId GetRegionIdAt(std::size_t index) const noexcept = 0;
};

}  // namespace Spark
