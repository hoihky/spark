#pragma once

#include <cstdint>

namespace Afire {

/**
 * Stable opaque id for a <c>GameObject</c> within a <c>GameWorld</c>.
 * Values are assigned monotonically and are not reused after destroy.
 * Prefer <c>EntityHandle</c> for long-lived weak references (id + generation).
 */
using EntityId = std::uint64_t;

inline constexpr EntityId kInvalidEntityId = 0;

}  // namespace Afire

