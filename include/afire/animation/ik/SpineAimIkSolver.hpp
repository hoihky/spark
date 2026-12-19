#pragma once

#include "afire/core/Array.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Transform.hpp"
#include "afire/math/Vector3.hpp"

#include <cstdint>

namespace Afire {

class Skeleton;

/**
 * Partial spine-chain rotation toward a world-space aim target.
 */
class SpineAimIkSolver {
public:
    void ApplyChain(
            const Skeleton& skeleton,
            Array<Transform>& pose,
            const Array<std::uint32_t>& jointIndices,
            const Vector3& targetWorld,
            float weight) const;

private:
    [[nodiscard]] Vector3 ExtractBoneForward(const Matrix4& jointWorld) const noexcept;
    void RotateJointToward(
            Transform& jointLocal,
            const Matrix4& parentWorld,
            const Vector3& jointWorldPosition,
            const Vector3& targetWorld,
            float jointWeight) const;
};

}  // namespace Afire
