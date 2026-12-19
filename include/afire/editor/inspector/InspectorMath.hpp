#pragma once

#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector3.hpp"

namespace Afire::Editor {

/** Euler angles in degrees (pitch X, yaw Y, roll Z) for Y-up scenes. */
[[nodiscard]] Vector3 QuaternionToEulerDegrees(const Quaternion& rotation) noexcept;
[[nodiscard]] Quaternion EulerDegreesToQuaternion(const Vector3& eulerDegrees) noexcept;

}  // namespace Afire::Editor
