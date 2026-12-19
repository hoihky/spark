#include "afire/gameplay/GameplayDamageDeal.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/gameplay/GameplayDamageApplier.hpp"
#include "afire/gameplay/GameplayTeamPolicy.hpp"

namespace Afire {

float GameplayDamageDeal::Apply(const float rawDamage) noexcept {
    if (target == nullptr) {
        return 0.0F;
    }
    if (teamPolicy != nullptr && instigator != nullptr && !teamPolicy->AllowsHostileAction(instigator, *target)) {
        return 0.0F;
    }
    return GameplayDamageApplier::ApplyToHealthHierarchy(*target, instigator, rawDamage, hurtboxNotifier);
}

}  // namespace Afire
