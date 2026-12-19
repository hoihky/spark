#include "afire/editor/inspector/widgets/HitscanWeapon3DInspectorWidget.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "afire/ui/afire/UiChild.hpp"
#include "afire/ui/afire/controls/AfireControls.hpp"

namespace Afire::Editor {

bool HitscanWeapon3DInspectorWidget::IsRelevantFor(const GameObject* const target) const noexcept {
    return target != nullptr && target->HasComponent<HitscanWeapon3DComponent>();
}

void HitscanWeapon3DInspectorWidget::BuildUi(Ui::IUiElement& parent, Ui::IUiControlsFactory& factory) {
    if (built) {
        return;
    }
    bindings.Reserve(8U);

    Ui::PanelDesc sectionDesc{};
    sectionDesc.id = Utf8String("inspector_hitscan_weapon_3d_section");
    sectionDesc.title = Utf8String("Hitscan Weapon 3D");
    auto sectionUp = factory.CreatePanel(sectionDesc);
    sectionPanel = sectionUp.Get();

    InspectorUiBuilder::AddSectionHeader(*sectionPanel, factory, "Hitscan Weapon 3D");
    InspectorUiBuilder::AddSlider(
            bindings, *sectionPanel, factory, "inspector_hitscan_damage", "Damage", 34.0F, 1.0F, 200.0F,
            OnDamageChanged, this);
    InspectorUiBuilder::AddSlider(
            bindings, *sectionPanel, factory, "inspector_hitscan_range", "Max Range", 120.0F, 1.0F, 400.0F,
            OnRangeChanged, this);
    InspectorUiBuilder::AddSlider(
            bindings, *sectionPanel, factory, "inspector_hitscan_cooldown", "Fire Cooldown", 0.12F, 0.0F, 2.0F,
            OnCooldownChanged, this);
    InspectorUiBuilder::AddSlider(
            bindings, *sectionPanel, factory, "inspector_hitscan_reload", "Reload Seconds", 1.35F, 0.1F, 5.0F,
            OnReloadChanged, this);
    InspectorUiBuilder::AddSlider(
            bindings, *sectionPanel, factory, "inspector_hitscan_mag", "Mag Capacity", 24.0F, 1.0F, 120.0F,
            OnMagChanged, this);
    InspectorUiBuilder::AddSlider(
            bindings, *sectionPanel, factory, "inspector_hitscan_reserve", "Reserve Capacity", 96.0F, 0.0F, 400.0F,
            OnReserveChanged, this);

    AdoptUiChild(parent, MoveTemp(sectionUp));
    built = true;
}

void HitscanWeapon3DInspectorWidget::SetSectionVisible(const bool visible) {
    if (sectionPanel != nullptr) {
        sectionPanel->SetVisible(visible);
    }
}

void HitscanWeapon3DInspectorWidget::SyncFromTarget(const InspectorWidgetContext& ctx) {
    activeCtx = ctx;
    if (!built || suppressSync || editTracker.HasPendingEdit()) {
        return;
    }
    if (!IsRelevantFor(ctx.target)) {
        return;
    }
    liveState = SetHitscanWeapon3DCommand::Capture(*ctx.target);
    if (bindings.GetSize() >= 6) {
        InspectorUiBuilder::SetSliderValue(bindings[0].slider, liveState.damage);
        InspectorUiBuilder::SetSliderValue(bindings[1].slider, liveState.maxRangeM);
        InspectorUiBuilder::SetSliderValue(bindings[2].slider, liveState.fireCooldownSeconds);
        InspectorUiBuilder::SetSliderValue(bindings[3].slider, liveState.reloadSeconds);
        InspectorUiBuilder::SetSliderValue(bindings[4].slider, static_cast<float>(liveState.magCapacity));
        InspectorUiBuilder::SetSliderValue(bindings[5].slider, static_cast<float>(liveState.reserveCapacity));
    }
}

void HitscanWeapon3DInspectorWidget::CommitPendingEdits(const InspectorWidgetContext& ctx) {
    if (!IsRelevantFor(ctx.target) || !ctx.CanEdit()) {
        editTracker.Cancel();
        return;
    }
    editTracker.TryCommit(
            liveState,
            [&](const HitscanWeapon3DInspectorState& before, const HitscanWeapon3DInspectorState& after) {
                if (SetHitscanWeapon3DCommand::NearlyEqual(before, after) || ctx.commandStack == nullptr) {
                    return;
                }
                auto command = MakeUnique<SetHitscanWeapon3DCommand>(*ctx.target, before, after);
                ctx.commandStack->Record(UniquePtr<IEditorCommand>(command.Release()));
            });
}

void HitscanWeapon3DInspectorWidget::CancelPendingEdits() {
    editTracker.Cancel();
}

void HitscanWeapon3DInspectorWidget::PrepareFrameContext(const InspectorWidgetContext& ctx) {
    activeCtx = ctx;
}

void HitscanWeapon3DInspectorWidget::ApplyLiveEdit() {
    if (!activeCtx.CanApplyLiveEdit() || !IsRelevantFor(activeCtx.target)) {
        return;
    }
    if (HitscanWeapon3DComponent* weapon = activeCtx.target->GetComponent<HitscanWeapon3DComponent>()) {
        suppressSync = true;
        weapon->damage = liveState.damage;
        weapon->maxRangeM = liveState.maxRangeM;
        weapon->fireCooldownSeconds = liveState.fireCooldownSeconds;
        weapon->reloadSeconds = liveState.reloadSeconds;
        weapon->magCapacity = liveState.magCapacity;
        weapon->reserveCapacity = liveState.reserveCapacity;
        suppressSync = false;
    }
}

void HitscanWeapon3DInspectorWidget::OnSliderChanged(const int index, const float value) {
    if (!activeCtx.CanApplyLiveEdit() || !IsRelevantFor(activeCtx.target)) {
        return;
    }
    editTracker.BeginEdit(SetHitscanWeapon3DCommand::Capture(*activeCtx.target));
    switch (index) {
        case 0:
            liveState.damage = value;
            break;
        case 1:
            liveState.maxRangeM = value;
            break;
        case 2:
            liveState.fireCooldownSeconds = value;
            break;
        case 3:
            liveState.reloadSeconds = value;
            break;
        case 4:
            liveState.magCapacity = static_cast<int>(value + 0.5F);
            break;
        case 5:
            liveState.reserveCapacity = static_cast<int>(value + 0.5F);
            break;
        default:
            break;
    }
    editTracker.MarkChanged();
    ApplyLiveEdit();
}

void HitscanWeapon3DInspectorWidget::OnDamageChanged(void* const userData, const float value) {
    static_cast<HitscanWeapon3DInspectorWidget*>(userData)->OnSliderChanged(0, value);
}

void HitscanWeapon3DInspectorWidget::OnRangeChanged(void* const userData, const float value) {
    static_cast<HitscanWeapon3DInspectorWidget*>(userData)->OnSliderChanged(1, value);
}

void HitscanWeapon3DInspectorWidget::OnCooldownChanged(void* const userData, const float value) {
    static_cast<HitscanWeapon3DInspectorWidget*>(userData)->OnSliderChanged(2, value);
}

void HitscanWeapon3DInspectorWidget::OnReloadChanged(void* const userData, const float value) {
    static_cast<HitscanWeapon3DInspectorWidget*>(userData)->OnSliderChanged(3, value);
}

void HitscanWeapon3DInspectorWidget::OnMagChanged(void* const userData, const float value) {
    static_cast<HitscanWeapon3DInspectorWidget*>(userData)->OnSliderChanged(4, value);
}

void HitscanWeapon3DInspectorWidget::OnReserveChanged(void* const userData, const float value) {
    static_cast<HitscanWeapon3DInspectorWidget*>(userData)->OnSliderChanged(5, value);
}

}  // namespace Afire::Editor
