#include "afire/editor/commands/SetHitscanWeapon3DCommand.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "afire/math/Constants.hpp"

#include <cmath>

namespace Afire::Editor {

namespace {

bool FloatNearlyEqual(const float a, const float b) noexcept {
    return std::fabs(a - b) <= Epsilon;
}

}  // namespace

SetHitscanWeapon3DCommand::SetHitscanWeapon3DCommand(
        GameObject& targetIn,
        HitscanWeapon3DInspectorState beforeIn,
        HitscanWeapon3DInspectorState afterIn)
    : target(&targetIn), before(beforeIn), after(afterIn) {}

void SetHitscanWeapon3DCommand::Apply(GameObject& target, const HitscanWeapon3DInspectorState& state) {
    HitscanWeapon3DComponent* weapon = target.GetComponent<HitscanWeapon3DComponent>();
    if (weapon == nullptr) {
        return;
    }
    weapon->damage = state.damage > 0.0F ? state.damage : 0.0F;
    weapon->maxRangeM = state.maxRangeM > 0.1F ? state.maxRangeM : 0.1F;
    weapon->fireCooldownSeconds = state.fireCooldownSeconds > 0.0F ? state.fireCooldownSeconds : 0.0F;
    weapon->reloadSeconds = state.reloadSeconds > 0.0F ? state.reloadSeconds : 0.0F;
    weapon->magCapacity = state.magCapacity > 0 ? state.magCapacity : 1;
    weapon->reserveCapacity = state.reserveCapacity >= 0 ? state.reserveCapacity : 0;
}

void SetHitscanWeapon3DCommand::Undo() {
    if (target != nullptr) {
        Apply(*target, before);
    }
}

void SetHitscanWeapon3DCommand::Redo() {
    if (target != nullptr) {
        Apply(*target, after);
    }
}

Utf8String SetHitscanWeapon3DCommand::GetDescription() const {
    if (target != nullptr) {
        Utf8String desc = Utf8String("Hitscan Weapon ");
        desc.AppendUtf8(target->GetName().CStr());
        return desc;
    }
    return Utf8String("Hitscan weapon edit");
}

bool SetHitscanWeapon3DCommand::NearlyEqual(
        const HitscanWeapon3DInspectorState& a,
        const HitscanWeapon3DInspectorState& b) noexcept {
    return FloatNearlyEqual(a.damage, b.damage) && FloatNearlyEqual(a.maxRangeM, b.maxRangeM)
        && FloatNearlyEqual(a.fireCooldownSeconds, b.fireCooldownSeconds)
        && FloatNearlyEqual(a.reloadSeconds, b.reloadSeconds) && a.magCapacity == b.magCapacity
        && a.reserveCapacity == b.reserveCapacity;
}

HitscanWeapon3DInspectorState SetHitscanWeapon3DCommand::Capture(GameObject& target) {
    HitscanWeapon3DInspectorState state{};
    if (const HitscanWeapon3DComponent* weapon = target.GetComponent<HitscanWeapon3DComponent>()) {
        state.damage = weapon->damage;
        state.maxRangeM = weapon->maxRangeM;
        state.fireCooldownSeconds = weapon->fireCooldownSeconds;
        state.reloadSeconds = weapon->reloadSeconds;
        state.magCapacity = weapon->magCapacity;
        state.reserveCapacity = weapon->reserveCapacity;
    }
    return state;
}

}  // namespace Afire::Editor
