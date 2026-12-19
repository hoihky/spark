#include "afire/gameplay/GameplayInteractionProcessor.hpp"

#include "afire/ecs/components/gameplay/InteractableComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/gameplay/GameplayInteractionCandidate.hpp"
#include "afire/gameplay/GameplayInteractionQuery.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace Afire {

bool GameplayInteractionProcessor::ProcessInteractPress(GameWorld& world, GameObject& instigator) noexcept {
    const GameplayInteractionCandidate candidate = query.FindBest(world, instigator);
    if (!candidate.IsValid()) {
        return false;
    }
    return candidate.GetInteractable()->TryInteract(instigator);
}

}  // namespace Afire
