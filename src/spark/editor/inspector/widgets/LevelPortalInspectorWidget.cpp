#include "spark/editor/inspector/widgets/LevelPortalInspectorWidget.hpp"

#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/world/LevelPortalComponent.hpp"
#include "spark/ui/spark/UiChild.hpp"
#include "spark/ui/spark/controls/SparkControls.hpp"

namespace Spark::Editor {

bool LevelPortalInspectorWidget::IsRelevantFor(const GameObject* const target) const noexcept {
    return target != nullptr && target->HasComponent<LevelPortalComponent>();
}

void LevelPortalInspectorWidget::BuildUi(Ui::IUiElement& parent, Ui::IUiControlsFactory& factory) {
    if (built) {
        return;
    }
    bindings.Reserve(2U);

    Ui::PanelDesc sectionDesc{};
    sectionDesc.id = Utf8String("inspector_level_portal_section");
    sectionDesc.title = Utf8String("Level Portal");
    auto sectionUp = factory.CreatePanel(sectionDesc);
    sectionPanel = sectionUp.Get();

    InspectorUiBuilder::AddSectionHeader(*sectionPanel, factory, "Level Portal");
    InspectorUiBuilder::AddMutedLabel(*sectionPanel, factory, "Destination (read-only)");

    Ui::LabelDesc pathDesc{};
    pathDesc.id = Utf8String("inspector_level_portal_path");
    pathDesc.text = Utf8String("(none)");
    auto pathUp = factory.CreateLabel(pathDesc);
    pathLabel = pathUp.Get();
    AdoptUiChild(*sectionPanel, MoveTemp(pathUp));

    Ui::CheckBoxDesc enabledDesc{};
    enabledDesc.id = Utf8String("inspector_level_portal_enabled");
    enabledDesc.label = Utf8String("Enabled");
    enabledDesc.value = true;
    auto enabledUp = factory.CreateCheckBox(enabledDesc);
    enabledBox = enabledUp.Get();
    Ui::UiBoolCallback enabledCb{};
    enabledCb.fn = OnEnabledChangedStatic;
    enabledCb.userData = this;
    enabledBox->SetOnChanged(enabledCb);
    AdoptUiChild(*sectionPanel, MoveTemp(enabledUp));

    Ui::CheckBoxDesc requireDesc{};
    requireDesc.id = Utf8String("inspector_level_portal_require_interact");
    requireDesc.label = Utf8String("Require Interact (E)");
    requireDesc.value = false;
    auto requireUp = factory.CreateCheckBox(requireDesc);
    requireInteractBox = requireUp.Get();
    Ui::UiBoolCallback requireCb{};
    requireCb.fn = OnRequireInteractChangedStatic;
    requireCb.userData = this;
    requireInteractBox->SetOnChanged(requireCb);
    AdoptUiChild(*sectionPanel, MoveTemp(requireUp));

    InspectorUiBuilder::AddSlider(
            bindings,
            *sectionPanel,
            factory,
            "inspector_level_portal_radius",
            "Proximity Radius",
            2.8F,
            0.5F,
            20.0F,
            OnRadiusChangedStatic,
            this);

    AdoptUiChild(parent, MoveTemp(sectionUp));
    built = true;
}

void LevelPortalInspectorWidget::SetSectionVisible(const bool visible) {
    if (sectionPanel != nullptr) {
        sectionPanel->SetVisible(visible);
    }
}

void LevelPortalInspectorWidget::SyncFromTarget(const InspectorWidgetContext& ctx) {
    activeCtx = ctx;
    if (!built || suppressSync || editTracker.HasPendingEdit()) {
        return;
    }
    if (!IsRelevantFor(ctx.target)) {
        return;
    }
    liveState = SetLevelPortalCommand::Capture(*ctx.target);
    if (pathLabel != nullptr) {
        pathLabel->SetText(
                Utf8String(liveState.destinationScenePath.IsEmpty() ? "(none)" : liveState.destinationScenePath.CStr()));
    }
    if (enabledBox != nullptr) {
        enabledBox->SetValue(liveState.enabled);
    }
    if (requireInteractBox != nullptr) {
        requireInteractBox->SetValue(liveState.requireInteract);
    }
    if (bindings.GetSize() > 0) {
        InspectorUiBuilder::SetSliderValue(bindings[0].slider, liveState.proximityRadiusM);
    }
}

void LevelPortalInspectorWidget::CommitPendingEdits(const InspectorWidgetContext& ctx) {
    if (!IsRelevantFor(ctx.target) || !ctx.CanEdit()) {
        editTracker.Cancel();
        return;
    }
    editTracker.TryCommit(liveState, [&](const LevelPortalInspectorState& before, const LevelPortalInspectorState& after) {
        if (SetLevelPortalCommand::NearlyEqual(before, after) || ctx.commandStack == nullptr) {
            return;
        }
        auto command = MakeUnique<SetLevelPortalCommand>(*ctx.target, before, after);
        ctx.commandStack->Record(UniquePtr<IEditorCommand>(command.Release()));
    });
}

void LevelPortalInspectorWidget::CancelPendingEdits() {
    editTracker.Cancel();
}

void LevelPortalInspectorWidget::PrepareFrameContext(const InspectorWidgetContext& ctx) {
    activeCtx = ctx;
}

void LevelPortalInspectorWidget::ApplyLiveEdit() {
    if (!activeCtx.CanApplyLiveEdit() || !IsRelevantFor(activeCtx.target)) {
        return;
    }
    if (LevelPortalComponent* portal = activeCtx.target->GetComponent<LevelPortalComponent>()) {
        suppressSync = true;
        portal->SetProximityRadiusM(liveState.proximityRadiusM);
        portal->SetEnabled(liveState.enabled);
        portal->SetRequireInteract(liveState.requireInteract);
        suppressSync = false;
    }
}

void LevelPortalInspectorWidget::OnEnabledChanged(const bool value) {
    if (!activeCtx.CanApplyLiveEdit() || !IsRelevantFor(activeCtx.target)) {
        return;
    }
    editTracker.BeginEdit(SetLevelPortalCommand::Capture(*activeCtx.target));
    liveState.enabled = value;
    editTracker.MarkChanged();
    ApplyLiveEdit();
}

void LevelPortalInspectorWidget::OnRequireInteractChanged(const bool value) {
    if (!activeCtx.CanApplyLiveEdit() || !IsRelevantFor(activeCtx.target)) {
        return;
    }
    editTracker.BeginEdit(SetLevelPortalCommand::Capture(*activeCtx.target));
    liveState.requireInteract = value;
    editTracker.MarkChanged();
    ApplyLiveEdit();
}

void LevelPortalInspectorWidget::OnRadiusChanged(const float value) {
    if (!activeCtx.CanApplyLiveEdit() || !IsRelevantFor(activeCtx.target)) {
        return;
    }
    editTracker.BeginEdit(SetLevelPortalCommand::Capture(*activeCtx.target));
    liveState.proximityRadiusM = value;
    editTracker.MarkChanged();
    ApplyLiveEdit();
}

void LevelPortalInspectorWidget::OnEnabledChangedStatic(void* const userData, const bool value) {
    static_cast<LevelPortalInspectorWidget*>(userData)->OnEnabledChanged(value);
}

void LevelPortalInspectorWidget::OnRequireInteractChangedStatic(void* const userData, const bool value) {
    static_cast<LevelPortalInspectorWidget*>(userData)->OnRequireInteractChanged(value);
}

void LevelPortalInspectorWidget::OnRadiusChangedStatic(void* const userData, const float value) {
    static_cast<LevelPortalInspectorWidget*>(userData)->OnRadiusChanged(value);
}

}  // namespace Spark::Editor
