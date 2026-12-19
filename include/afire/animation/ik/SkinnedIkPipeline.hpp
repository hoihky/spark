#pragma once

#include "afire/animation/ik/FootIkLimbSolver.hpp"
#include "afire/animation/ik/IkGroundProbe.hpp"
#include "afire/animation/ik/SpineAimIkSolver.hpp"
#include "afire/animation/ik/TwoBoneIkSolver.hpp"
#include "afire/core/Array.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Transform.hpp"

namespace Afire {

class AimIkComponent;
class AnimatorComponent;
class FootIkComponent;
class GameObject;
class GameWorld;

/**
 * Post-animation IK pipeline (foot placement + spine aim) applied to a sampled pose.
 */
class SkinnedIkPipeline {
public:
    void SetGroundProbe(const IkGroundProbe& probe) noexcept { groundProbe = &probe; }

    bool Apply(
            GameObject& owner,
            const Matrix4& ownerWorld,
            const AnimatorComponent& animator,
            Array<Transform>& pose) const;

private:
    const IkGroundProbe* groundProbe = nullptr;
    TwoBoneIkSolver twoBoneSolver{};
    SpineAimIkSolver spineAimSolver{};
    FootIkLimbSolver footLimbSolver{twoBoneSolver};

    void ApplyFootIk(
            GameObject& owner,
            const Matrix4& ownerWorld,
            const Skeleton& skeleton,
            const FootIkComponent& footIk,
            Array<Transform>& pose) const;

    void ApplyAimIk(
            GameObject& owner,
            const Matrix4& ownerWorld,
            const Skeleton& skeleton,
            const AimIkComponent& aimIk,
            Array<Transform>& pose) const;

    [[nodiscard]] Vector3 ToWorldPosition(const Matrix4& ownerWorld, const Vector3& skeletonPosition) const noexcept;
    [[nodiscard]] Vector3 ToSkeletonPosition(const Matrix4& ownerWorld, const Vector3& worldPosition) const;
};

}  // namespace Afire
