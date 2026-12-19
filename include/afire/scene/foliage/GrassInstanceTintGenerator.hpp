#pragma once

#include "afire/math/Vector3.hpp"
#include "afire/math/Vector4.hpp"

namespace Afire {

/** Per-blade albedo variation from deterministic hashes (F2 scatter). */
class GrassInstanceTintGenerator {
public:
    [[nodiscard]] static Vector4 BuildTint(const Vector3& baseTint, float hashA, float hashB, float hashC) noexcept;
};

}  // namespace Afire
