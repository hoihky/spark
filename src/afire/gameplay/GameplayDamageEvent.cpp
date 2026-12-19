#include "afire/gameplay/GameplayDamageEvent.hpp"

#include "afire/gameplay/DamageTypes.hpp"

namespace Afire {

GameplayDamageEvent::GameplayDamageEvent(const DamageSignalPayload& payload) noexcept
    : requestedAmount(payload.amount),
      appliedAmount(payload.applied),
      instigator(payload.instigator),
      target(payload.target) {}

bool GameplayDamageEvent::TryFromSignal(
        const SignalId id,
        const SignalPayload& payload,
        GameplayDamageEvent& out) noexcept {
    if (id != SignalId::DamageApplied || payload.ptr == nullptr) {
        return false;
    }
    const DamageSignalPayload* damage = static_cast<const DamageSignalPayload*>(payload.ptr);
    out = GameplayDamageEvent{*damage};
    return true;
}

}  // namespace Afire
