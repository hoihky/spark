#pragma once

#include "afire/core/Array.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/foliage/FoliageInstanceRecord.hpp"

namespace Afire {

/** Nearest-instance selection for grass merge budgets (no full-array sort). */
class GrassFieldInstanceDistanceSort {
public:
    static std::size_t AppendNearestWithinView(
            const Array<FoliageInstanceRecord>& source,
            const Vector3& viewWorld,
            float maxViewDistanceSq,
            std::uint32_t maxCount,
            Array<FoliageInstanceRecord>& dest,
            Array<bool>& pickedScratch) noexcept;
};

}  // namespace Afire
