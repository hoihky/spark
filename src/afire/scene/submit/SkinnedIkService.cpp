#include "afire/scene/submit/SkinnedIkService.hpp"

#include "afire/ecs/components/animation/AimIkComponent.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/animation/FootIkComponent.hpp"
#include "afire/ecs/GameObject.hpp"

namespace Afire {

bool SkinnedIkService::ObjectUsesIk(const GameObject& owner) noexcept {
    const FootIkComponent* footIk = owner.GetComponent<FootIkComponent>();
    if (footIk != nullptr && footIk->IsEnabled()) {
        return true;
    }
    const AimIkComponent* aimIk = owner.GetComponent<AimIkComponent>();
    return aimIk != nullptr && aimIk->IsEnabled();
}

bool SkinnedIkService::ApplyToPose(
        GameObject& owner,
        const Matrix4& ownerWorld,
        const AnimatorComponent& animator,
        Array<Transform>& pose) {
    pipeline.SetGroundProbe(groundProbe);
    return pipeline.Apply(owner, ownerWorld, animator, pose);
}

}  // namespace Afire
