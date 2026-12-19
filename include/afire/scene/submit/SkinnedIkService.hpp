#pragma once

#include "afire/animation/ik/IkGroundProbe.hpp"
#include "afire/animation/ik/SkinnedIkPipeline.hpp"
#include "afire/core/Array.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Transform.hpp"

namespace Afire {

class AnimatorComponent;
class FootIkComponent;
class AimIkComponent;
class GameObject;
class PhysicsQueryWorld3D;

/**
 * Per-world coordinator for skinned IK (ground probe + pose post-process pipeline).
 */
class SkinnedIkService {
public:
    void SetPhysicsQueryWorld(PhysicsQueryWorld3D* queries) noexcept { groundProbe.SetPhysicsQueryWorld(queries); }
    void SetFallbackGroundHeight(float height) noexcept { groundProbe.SetFallbackPlaneHeight(height); }

    [[nodiscard]] static bool ObjectUsesIk(const GameObject& owner) noexcept;

    bool ApplyToPose(
            GameObject& owner,
            const Matrix4& ownerWorld,
            const AnimatorComponent& animator,
            Array<Transform>& pose);

private:
    IkGroundProbe groundProbe{};
    SkinnedIkPipeline pipeline{};
};

}  // namespace Afire
