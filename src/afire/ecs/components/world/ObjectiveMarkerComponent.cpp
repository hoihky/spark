#include "afire/ecs/components/world/ObjectiveMarkerComponent.hpp"

namespace Afire {

bool ObjectiveMarkerComponent::TryIncrementProgress() noexcept {
    if (completed) {
        return false;
    }
    ++completedCount;
    if (completedCount >= requiredCount) {
        completed = true;
        completedCount = requiredCount;
    }
    return true;
}

}  // namespace Afire