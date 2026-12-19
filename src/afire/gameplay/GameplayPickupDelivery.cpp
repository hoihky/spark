#include "afire/gameplay/GameplayPickupDelivery.hpp"

#include "afire/ecs/components/gameplay/GameplayInventoryCollectorComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/gameplay/GameplayItemStack.hpp"

namespace Afire {

bool GameplayPickupDelivery::TryDeliverToCollector(
        GameObject& collector,
        const char* itemId,
        const int quantity,
        GameObject* pickupOwner) noexcept {
    GameplayInventoryCollectorComponent* sink = GameplayInventoryCollectorComponent::FindOnHierarchy(collector);
    if (sink == nullptr) {
        return false;
    }
    return sink->TryReceive(GameplayItemStack{itemId, quantity}, pickupOwner);
}

}  // namespace Afire
