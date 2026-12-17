#include "spark/editor/commands/SetLevelPortalCommand.hpp"

#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/world/LevelPortalComponent.hpp"
#include "spark/math/Constants.hpp"

#include <cmath>
#include <cstring>

namespace Spark::Editor {

namespace {

bool FloatNearlyEqual(const float a, const float b) noexcept {
    return std::fabs(a - b) <= Epsilon;
}

}  // namespace

SetLevelPortalCommand::SetLevelPortalCommand(
        GameObject& targetIn,
        LevelPortalInspectorState beforeIn,
        LevelPortalInspectorState afterIn)
    : target(&targetIn), before(MoveTemp(beforeIn)), after(MoveTemp(afterIn)) {}

void SetLevelPortalCommand::Apply(GameObject& target, const LevelPortalInspectorState& state) {
    LevelPortalComponent* portal = target.GetComponent<LevelPortalComponent>();
    if (portal == nullptr) {
        return;
    }
    portal->SetDestinationScenePath(state.destinationScenePath.CStr());
    portal->SetSpawnName(state.spawnName.CStr());
    portal->SetProximityRadiusM(state.proximityRadiusM);
    portal->SetEnabled(state.enabled);
    portal->SetRequireInteract(state.requireInteract);
}

void SetLevelPortalCommand::Undo() {
    if (target != nullptr) {
        Apply(*target, before);
    }
}

void SetLevelPortalCommand::Redo() {
    if (target != nullptr) {
        Apply(*target, after);
    }
}

Utf8String SetLevelPortalCommand::GetDescription() const {
    if (target != nullptr) {
        Utf8String desc = Utf8String("Level Portal ");
        desc.AppendUtf8(target->GetName().CStr());
        return desc;
    }
    return Utf8String("Level portal edit");
}

bool SetLevelPortalCommand::NearlyEqual(
        const LevelPortalInspectorState& a,
        const LevelPortalInspectorState& b) noexcept {
    return FloatNearlyEqual(a.proximityRadiusM, b.proximityRadiusM) && a.enabled == b.enabled
        && a.requireInteract == b.requireInteract
        && std::strcmp(a.destinationScenePath.CStr(), b.destinationScenePath.CStr()) == 0
        && std::strcmp(a.spawnName.CStr(), b.spawnName.CStr()) == 0;
}

LevelPortalInspectorState SetLevelPortalCommand::Capture(GameObject& target) {
    LevelPortalInspectorState state{};
    if (const LevelPortalComponent* portal = target.GetComponent<LevelPortalComponent>()) {
        state.destinationScenePath = portal->GetDestinationScenePath();
        state.spawnName = portal->GetSpawnName();
        state.proximityRadiusM = portal->GetProximityRadiusM();
        state.enabled = portal->IsEnabled();
        state.requireInteract = portal->GetRequireInteract();
    }
    return state;
}

}  // namespace Spark::Editor
