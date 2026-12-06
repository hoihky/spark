#include "spark/ecs/components/world/ObjectiveMarkerComponent.hpp"

namespace Spark {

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

}  // namespace Spark