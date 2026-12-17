#pragma once

#include <cstdint>

namespace Spark {

/** Stable open-world region / cell id (OPEN_WORLD A1). Zero is invalid. */
using WorldRegionId = std::uint32_t;

inline constexpr WorldRegionId kInvalidWorldRegionId = 0;

}  // namespace Spark
