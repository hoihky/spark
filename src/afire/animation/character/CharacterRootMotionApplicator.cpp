#include "afire/animation/character/CharacterRootMotionApplicator.hpp"

#include "afire/animation/character/MotionArbitrator.hpp"
#include "afire/ecs/GameObject.hpp"

namespace Afire {

CharacterRootMotionApplicator::CharacterRootMotionApplicator(MotionArbitrator& arbitratorIn) noexcept
        : arbitrator(arbitratorIn) {}

void CharacterRootMotionApplicator::Apply(GameObject& /*target*/, const Vector3& worldDelta) {
    arbitrator.AccumulateRootMotionDelta(worldDelta);
}

}  // namespace Afire
