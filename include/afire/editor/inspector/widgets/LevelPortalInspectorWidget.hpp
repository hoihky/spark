#pragma once

#include "afire/core/Array.hpp"
#include "afire/editor/commands/SetLevelPortalCommand.hpp"
#include "afire/editor/inspector/IInspectorWidget.hpp"
#include "afire/editor/inspector/InspectorEditTracker.hpp"
#include "afire/editor/inspector/InspectorUiBuilder.hpp"
#include "afire/ui/controls/IUiControls.hpp"

namespace Afire::Editor {

class LevelPortalInspectorWidget final : public IInspectorWidget {
public:
    [[nodiscard]] ComponentKind GetComponentKind() const noexcept override { return ComponentKind::LevelPortal; }
    [[nodiscard]] bool IsRelevantFor(const GameObject* target) const noexcept override;

    void BuildUi(Ui::IUiElement& parent, Ui::IUiControlsFactory& factory) override;
    void SetSectionVisible(bool visible) override;
    void SyncFromTarget(const InspectorWidgetContext& ctx) override;
    void CommitPendingEdits(const InspectorWidgetContext& ctx) override;
    void CancelPendingEdits() override;
    void PrepareFrameContext(const InspectorWidgetContext& ctx) override;
    [[nodiscard]] bool HasPendingEdits() const noexcept override { return editTracker.HasPendingEdit(); }

private:
    void OnEnabledChanged(bool value);
    void OnRequireInteractChanged(bool value);
    void OnRadiusChanged(float value);
    void ApplyLiveEdit();

    static void OnEnabledChangedStatic(void* userData, bool value);
    static void OnRequireInteractChangedStatic(void* userData, bool value);
    static void OnRadiusChangedStatic(void* userData, float value);

    Ui::IPanel* sectionPanel = nullptr;
    Ui::ILabel* pathLabel = nullptr;
    Ui::ICheckBox* enabledBox = nullptr;
    Ui::ICheckBox* requireInteractBox = nullptr;
    Array<InspectorSliderBinding> bindings{};
    InspectorEditTracker<LevelPortalInspectorState> editTracker{};
    InspectorWidgetContext activeCtx{};
    LevelPortalInspectorState liveState{};
    bool suppressSync = false;
    bool built = false;
};

}  // namespace Afire::Editor
