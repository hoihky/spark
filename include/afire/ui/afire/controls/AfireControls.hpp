#pragma once

#include "afire/ui/controls/IUiControls.hpp"
#include "afire/ui/core/UiElementBase.hpp"
#include "afire/ui/factory/ControlDesc.hpp"

#include "afire/engine/IInput.hpp"

namespace Afire {

class UiCanvasComponent;

namespace Ui {

class AfireButton final : public IButton, public UiElementBase {
public:
    explicit AfireButton(const ButtonDesc& desc);

    void SetLabel(Utf8String labelIn) override;
    [[nodiscard]] Utf8StringView GetLabel() const noexcept override { return label; }
    void SetOnClick(UiVoidCallback handler) override { onClick = handler; }
    /** When set, pointer-up invokes this instead of <c>SetOnClick</c> (modifiers + canvas for list rows). */
    void SetOnClickWithFrame(UiFrameVoidCallback handler) noexcept { onClickWithFrame = handler; }
    void ClearOnClickWithFrame() noexcept { onClickWithFrame = {}; }
    [[nodiscard]] bool WasClickedThisFrame() const noexcept override { return clickedThisFrame; }

    void SetFontSize(float px) noexcept { fontPx = px; }
    void SetLabelBold(bool boldIn) noexcept { labelBold = boldIn; }
    void SetAccentSelected(bool selected) noexcept { accentSelected = selected; }
    void SetOpaqueSurface(bool opaque) noexcept { opaqueSurface = opaque; }

    void OnPointerUp(const UiFrameInput& input, UiCanvasComponent& canvas) override;

protected:
    void DoMeasure(const UiMeasureConstraints& constraints, UiSize& outDesired) override;
    void DoPaint(IUiRenderer& renderer) override;

private:
    Utf8String label{};
    UiVoidCallback onClick{};
    UiFrameVoidCallback onClickWithFrame{};
    bool clickedThisFrame = false;
    float fontPx = 0.0F;
    bool labelBold = false;
    bool accentSelected = false;
    bool opaqueSurface = false;
};

class AfirePanel final : public IPanel, public UiElementBase {
public:
    explicit AfirePanel(const PanelDesc& desc);

    void SetTitle(Utf8String titleIn) override;
    void SetViewportChrome(bool enabled) noexcept { viewportChrome = enabled; }
    [[nodiscard]] bool IsOpen() const noexcept override { return open; }

    [[nodiscard]] PanelDesc ExportDesc() const noexcept;
    void ImportDesc(const PanelDesc& desc) noexcept;

protected:
    void DoMeasure(const UiMeasureConstraints& constraints, UiSize& outDesired) override;
    void Arrange(const Rect& finalBounds) override;
    void DoArrangeChildren() override;
    void Paint(IUiRenderer& renderer) override;
    void DoPaint(IUiRenderer& renderer) override;

private:
    Utf8String title{};
    bool open = true;
    float designWidth = 0.0F;
    float designHeight = 0.0F;
    bool anchorRight = false;
    float edgeMargin = 8.0F;
    bool centerInParent = false;
    bool viewportChrome = false;
};

class AfireLabel final : public ILabel, public UiElementBase {
public:
    explicit AfireLabel(const LabelDesc& desc);

    void SetText(Utf8String textIn) override;
    void SetMuted(bool mutedIn) override { muted = mutedIn; }
    [[nodiscard]] Utf8StringView GetText() const noexcept { return text; }
    [[nodiscard]] bool IsMuted() const noexcept { return muted; }

protected:
    void DoMeasure(const UiMeasureConstraints& constraints, UiSize& outDesired) override;
    void DoPaint(IUiRenderer& renderer) override;

private:
    Utf8String text{};
    bool muted = false;
};

class AfireSeparator final : public ISeparator, public UiElementBase {
public:
    explicit AfireSeparator(const SeparatorDesc& desc);

protected:
    void DoMeasure(const UiMeasureConstraints& constraints, UiSize& outDesired) override;
    void DoPaint(IUiRenderer& renderer) override;
};

class AfireSlider final : public ISlider, public UiElementBase {
public:
    explicit AfireSlider(const SliderDesc& desc);

    void SetValue(float valueIn) override;
    [[nodiscard]] float GetValue() const noexcept override { return value; }
    void SetRange(float minValueIn, float maxValueIn) override;
    [[nodiscard]] float GetMinValue() const noexcept { return minValue; }
    [[nodiscard]] float GetMaxValue() const noexcept { return maxValue; }
    void SetOnChanged(UiFloatCallback handler) override { onChanged = handler; }
    [[nodiscard]] Utf8StringView GetLabel() const noexcept { return label; }

    [[nodiscard]] bool WantsKeyboardFocus() const override { return true; }
    void ProcessKeyInput(IInput& input) override;
    void OnPointerDown(const UiFrameInput& input, UiCanvasComponent& canvas) override;
    void OnPointerDrag(const UiFrameInput& input, UiCanvasComponent& canvas) override;
    void OnPointerUp(const UiFrameInput& input, UiCanvasComponent& canvas) override;

protected:
    void DoMeasure(const UiMeasureConstraints& constraints, UiSize& outDesired) override;
    void DoPaint(IUiRenderer& renderer) override;

private:
    void ApplyPointerX(float mx);

    Utf8String label{};
    float value = 0.0F;
    float minValue = 0.0F;
    float maxValue = 1.0F;
    UiFloatCallback onChanged{};
    bool dragging = false;
};

class AfireCheckBox final : public ICheckBox, public UiElementBase {
public:
    explicit AfireCheckBox(const CheckBoxDesc& desc);

    void SetValue(bool valueIn) override { value = valueIn; }
    [[nodiscard]] bool GetValue() const noexcept override { return value; }
    void SetOnChanged(UiBoolCallback handler) override { onChanged = handler; }
    [[nodiscard]] Utf8StringView GetLabel() const noexcept { return label; }

    [[nodiscard]] bool WantsKeyboardFocus() const override { return true; }
    void ProcessKeyInput(IInput& input) override;
    void OnPointerUp(const UiFrameInput& input, UiCanvasComponent& canvas) override;

protected:
    void DoMeasure(const UiMeasureConstraints& constraints, UiSize& outDesired) override;
    void DoPaint(IUiRenderer& renderer) override;

private:
    Utf8String label{};
    bool value = false;
    UiBoolCallback onChanged{};
};

class AfireDockWorkspace final : public IDockWorkspace, public UiElementBase {
public:
    explicit AfireDockWorkspace(const DockWorkspaceDesc& desc);

    IUiElement* GetLeftPane() noexcept override { return leftPane; }
    IUiElement* GetCenterPane() noexcept override { return centerPane; }
    IUiElement* GetRightPane() noexcept override { return rightPane; }

    void ToggleLeftCollapsed() noexcept override;
    void ToggleRightCollapsed() noexcept override;
    [[nodiscard]] Rect GetCenterBounds() const noexcept override { return centerBounds; }
    void SetLeftWidth(float width) noexcept override;
    [[nodiscard]] float GetLeftWidth() const noexcept override { return leftWidth; }
    void SetRightWidth(float width) noexcept override;
    [[nodiscard]] float GetRightWidth() const noexcept override { return rightWidth; }

protected:
    void DoMeasure(const UiMeasureConstraints& constraints, UiSize& outDesired) override;
    void DoArrangeChildren() override;
    void DoPaint(IUiRenderer& renderer) override;

private:
    [[nodiscard]] float EffectiveLeftWidth() const noexcept;
    [[nodiscard]] float EffectiveRightWidth() const noexcept;

    AfirePanel* leftPane = nullptr;
    AfirePanel* centerPane = nullptr;
    AfirePanel* rightPane = nullptr;
    Rect centerBounds{};
    float leftWidth = 280.0F;
    float rightWidth = 320.0F;
    bool leftCollapsed = false;
    bool rightCollapsed = false;
};

}  // namespace Ui
}  // namespace Afire
