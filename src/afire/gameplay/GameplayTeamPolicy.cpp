#include "afire/gameplay/GameplayTeamPolicy.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/gameplay/GameplayTeamAffiliation.hpp"
#include "afire/gameplay/GameplayTeamId.hpp"
#include "afire/gameplay/GameplayTeamRelation.hpp"

namespace Afire {

GameplayTeamRelation GameplayTeamPolicy::Classify(
        const GameObject* source,
        const GameObject& target) const noexcept {
    if (source == &target) {
        return GameplayTeamRelation{GameplayTeamRelation::Value::Self};
    }
    const GameplayTeamId sourceTeam =
            source != nullptr ? GameplayTeamAffiliation::Resolve(*source) : GameplayTeamId{};
    const GameplayTeamId targetTeam = GameplayTeamAffiliation::Resolve(target);
    if (sourceTeam.IsNeutral() || targetTeam.IsNeutral()) {
        return GameplayTeamRelation{GameplayTeamRelation::Value::Neutral};
    }
    if (sourceTeam == targetTeam) {
        return GameplayTeamRelation{GameplayTeamRelation::Value::Ally};
    }
    return GameplayTeamRelation{GameplayTeamRelation::Value::Enemy};
}

bool GameplayTeamPolicy::AllowsHostileAction(const GameObject* source, const GameObject& target) const noexcept {
    const GameplayTeamRelation relation = Classify(source, target);
    switch (relation.GetValue()) {
        case GameplayTeamRelation::Value::Self:
            return false;
        case GameplayTeamRelation::Value::Ally:
            return allowFriendlyFire;
        case GameplayTeamRelation::Value::Enemy:
            return true;
        case GameplayTeamRelation::Value::Neutral:
            return true;
    }
    return true;
}

}  // namespace Afire
