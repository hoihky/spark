#pragma once

#include "afire/core/Array.hpp"
#include "afire/scene/lod/MeshLodLevel.hpp"

#include <cstdint>

namespace Afire {

/** Distance + hysteresis LOD index selection (OPEN_WORLD C1–C2, FOLIAGE F4). */
class MeshLodSelector final {
public:
    [[nodiscard]] static std::uint32_t SelectIndex(
            const Array<MeshLodLevel>& levels,
            float cameraDistanceMeters,
            std::uint32_t& activeIndexInOut,
            float hysteresisMeters) noexcept;

    /** Per-instance instancing: distance-only LOD (no shared hysteresis state). */
    [[nodiscard]] static std::uint32_t SelectIndexStateless(
            const Array<MeshLodLevel>& levels,
            float cameraDistanceMeters) noexcept;
};

}  // namespace Afire