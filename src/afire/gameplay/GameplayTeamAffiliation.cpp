#include "afire/gameplay/GameplayTeamAffiliation.hpp"

#include "afire/ecs/components/gameplay/GameplayTeamComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/gameplay/GameplayTeamId.hpp"

namespace Afire {

GameplayTeamId GameplayTeamAffiliation::Resolve(const GameObject& object) noexcept {
    for (const GameObject* node = &object; node != nullptr; node = node->GetParent()) {
        if (const GameplayTeamComponent* team = node->GetComponent<GameplayTeamComponent>()) {
            return team->GetGameplayTeam();
        }
    }
    return GameplayTeamId{};
}

}  // namespace Afire
