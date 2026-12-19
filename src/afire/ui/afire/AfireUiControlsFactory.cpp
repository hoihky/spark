#include "afire/ui/afire/AfireUiControlsFactory.hpp"

#include "afire/ui/afire/controls/AfireControls.hpp"
#include "afire/ui/afire/controls/AfireList.hpp"
#include "afire/ui/afire/controls/AfireMultiSelectList.hpp"
#include "afire/ui/afire/controls/AfireScrollPanel.hpp"
#include "afire/ui/afire/controls/AfireTextBox.hpp"
#include "afire/ui/afire/controls/AfireTreeView.hpp"

namespace Afire::Ui {

UniquePtr<IUiButton> AfireUiControlsFactory::CreateButton(const ButtonDesc& desc) {
    return UniquePtr<IUiButton>(new AfireButton(desc));
}

UniquePtr<ISlider> AfireUiControlsFactory::CreateSlider(const SliderDesc& desc) {
    return UniquePtr<ISlider>(new AfireSlider(desc));
}

UniquePtr<ICheckBox> AfireUiControlsFactory::CreateCheckBox(const CheckBoxDesc& desc) {
    return UniquePtr<ICheckBox>(new AfireCheckBox(desc));
}

UniquePtr<IPanel> AfireUiControlsFactory::CreatePanel(const PanelDesc& desc) {
    return UniquePtr<IPanel>(new AfirePanel(desc));
}

UniquePtr<ILabel> AfireUiControlsFactory::CreateLabel(const LabelDesc& desc) {
    return UniquePtr<ILabel>(new AfireLabel(desc));
}

UniquePtr<ITextBox> AfireUiControlsFactory::CreateTextBox(const TextFieldDesc& desc) {
    return UniquePtr<ITextBox>(new AfireTextBox(desc));
}

UniquePtr<ISeparator> AfireUiControlsFactory::CreateSeparator(const SeparatorDesc& desc) {
    return UniquePtr<ISeparator>(new AfireSeparator(desc));
}

UniquePtr<IScrollPanel> AfireUiControlsFactory::CreateScrollPanel(const ScrollPanelDesc& desc) {
    return UniquePtr<IScrollPanel>(new AfireScrollPanel(desc));
}

UniquePtr<IDockWorkspace> AfireUiControlsFactory::CreateDockWorkspace(const DockWorkspaceDesc& desc) {
    return UniquePtr<IDockWorkspace>(new AfireDockWorkspace(desc));
}

UniquePtr<IList> AfireUiControlsFactory::CreateList(const ListDesc& desc) {
    return UniquePtr<IList>(new AfireList(desc));
}

UniquePtr<IMultiSelectList> AfireUiControlsFactory::CreateMultiSelectList(const MultiSelectListDesc& desc) {
    return UniquePtr<IMultiSelectList>(new AfireMultiSelectList(desc));
}

UniquePtr<ITreeView> AfireUiControlsFactory::CreateTreeView(const TreeViewDesc& desc) {
    return UniquePtr<ITreeView>(new AfireTreeView(desc));
}

}  // namespace Afire::Ui
