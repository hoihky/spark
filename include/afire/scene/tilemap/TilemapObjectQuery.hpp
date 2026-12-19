#pragma once

#include "afire/core/Array.hpp"
#include "afire/ai/path/GridPathfinder.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/tilemap/TilemapObject.hpp"
#include "afire/scene/tilemap/TilemapGridCoordinates.hpp"

namespace Afire {

/** Object-layer queries against a <c>TilemapGridFrame</c>. */
class TilemapObjectQuery final {
public:
    [[nodiscard]] Vector3 MarkerWorldPosition(
            const TilemapObjectMarker& marker,
            const TilemapGridFrame& frame) const noexcept;

    void CollectMarkersAtCell(
            const Array<TilemapObjectLayer>& layers,
            std::uint32_t layerIndex,
            const GridPathfinder::Cell& cell,
            Array<const TilemapObjectMarker*>& outMarkers) const;

    void CollectMarkersByType(
            const Array<TilemapObjectLayer>& layers,
            const Utf8String& typeId,
            Array<const TilemapObjectMarker*>& outMarkers) const;

    [[nodiscard]] const TilemapObjectProperty* FindProperty(
            const TilemapObjectMarker& marker,
            const char* key) const noexcept;
};

}  // namespace Afire
