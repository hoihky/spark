#pragma once

#include "afire/core/Array.hpp"
#include "afire/editor/commands/SetHitscanWeapon3DCommand.hpp"
#include "afire/editor/inspector/IInspectorWidget.hpp"
#include "afire/editor/inspector/InspectorEditTracker.hpp"
#include "afire/editor/inspector/InspectorUiBuilder.hpp"

namespace Afire::Editor {

class HitscanWeapon3DInspectorWidget final : public IInspectorWidget {
public:
    [[nodiscard]] ComponentKind GetComponentKind() const noexcept override {
        return ComponentKind::HitscanWeapon3D;
    }
    [[nodiscard]] bool IsRelevantFor(const GameObject* target) const noexcept override;

    void BuildUi(Ui::IUiElement& parent, Ui::IUiControlsFactory& factory) override;
    void SetSectionVisible(bool visible) override;
    void SyncFromTarget(const InspectorWidgetContext& ctx) override;
    void CommitPendingEdits(const InspectorWidgetContext& ctx) override;
    void CancelPendingEdits() override;
    void PrepareFrameContext(const InspectorWidgetContext& ctx) override;
    [[nodiscard]] bool HasPendingEdits() const noexcept override { return editTracker.HasPendingEdit(); }

private:
    void OnSliderChanged(int index, float value);
    void ApplyLiveEdit();

    static void OnDamageChanged(void* userData, float value);
    static void OnRangeChanged(void* userData, float value);
    static void OnCooldownChanged(void* userData, float value);
    static void OnReloadChanged(void* userData, float value);
    static void OnMagChanged(void* userData, float value);
    static void OnReserveChanged(void* userData, float value);

    Ui::IPanel* sectionPanel = nullptr;
    Array<InspectorSliderBinding> bindings{};
    InspectorEditTracker<HitscanWeapon3DInspectorState> editTracker{};
    InspectorWidgetContext activeCtx{};
    HitscanWeapon3DInspectorState liveState{};
    bool suppressSync = false;
    bool built = false;
};

}  // namespace Afire::Editor
