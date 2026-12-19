#pragma once

#include "afire/core/UniquePtr.hpp"
#include "afire/ui/controls/IUiControls.hpp"
#include "afire/ui/factory/ControlDesc.hpp"

namespace Afire::Ui {

/**
 * Abstract Factory: creates families of UI controls for a single backend (Afire native or Dear ImGui).
 */
class IUiControlsFactory {
public:
    virtual ~IUiControlsFactory() = default;

    virtual UniquePtr<IUiButton> CreateButton(const ButtonDesc& desc) = 0;
    virtual UniquePtr<ISlider> CreateSlider(const SliderDesc& desc) = 0;
    virtual UniquePtr<ICheckBox> CreateCheckBox(const CheckBoxDesc& desc) = 0;
    virtual UniquePtr<IPanel> CreatePanel(const PanelDesc& desc) = 0;
    virtual UniquePtr<ILabel> CreateLabel(const LabelDesc& desc) = 0;
    virtual UniquePtr<ITextBox> CreateTextBox(const TextFieldDesc& desc) = 0;
    virtual UniquePtr<ISeparator> CreateSeparator(const SeparatorDesc& desc) = 0;
    virtual UniquePtr<IScrollPanel> CreateScrollPanel(const ScrollPanelDesc& desc) = 0;
    virtual UniquePtr<IDockWorkspace> CreateDockWorkspace(const DockWorkspaceDesc& desc) = 0;
    virtual UniquePtr<IList> CreateList(const ListDesc& desc) = 0;
    virtual UniquePtr<IMultiSelectList> CreateMultiSelectList(const MultiSelectListDesc& desc) = 0;
    virtual UniquePtr<ITreeView> CreateTreeView(const TreeViewDesc& desc) = 0;
};

}  // namespace Afire::Ui
