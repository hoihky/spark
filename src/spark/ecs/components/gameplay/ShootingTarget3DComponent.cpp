#include "spark/ecs/components/gameplay/ShootingTarget3DComponent.hpp"

#include "spark/ecs/components/gameplay/HealthComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/Signal.hpp"
#include "spark/gameplay/DamageTypes.hpp"

#include <algorithm>

namespace Spark {

void ShootingTarget3DComponent::SetRegenDelaySeconds(const float seconds) noexcept {
    regenDelaySeconds = std::max(0.1F, seconds);
}

void ShootingTarget3DComponent::OnSignal(
        GameObject& /*owner*/,
        const SignalId id,
        const SignalPayload& /*payload*/) {
    if (!enabled || id != SignalId::DamageApplied) {
        return;
    }
    pendingRegen = true;
    timeSinceDamage = 0.0F;
}

void ShootingTarget3DComponent::OnUpdate(
        const FrameTiming& timing,
        GameObject& owner,
        IEngineContext& /*context*/) {
    if (!enabled || !pendingRegen) {
        return;
    }
    timeSinceDamage += timing.deltaTimeSeconds;
    if (timeSinceDamage >= regenDelaySeconds) {
        TryRegenHealth(owner);
        pendingRegen = false;
        timeSinceDamage = 0.0F;
    }
}

void ShootingTarget3DComponent::TryRegenHealth(GameObject& owner) noexcept {
    HealthComponent* health = owner.GetComponent<HealthComponent>();
    if (health == nullptr) {
        return;
    }
    health->ResetToFull();
}

}  // namespace Spark