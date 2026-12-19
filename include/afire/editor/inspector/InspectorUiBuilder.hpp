#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/ui/controls/IUiControls.hpp"
#include "afire/ui/core/IUiElement.hpp"
#include "afire/ui/core/UiElementBase.hpp"

namespace Afire::Ui {
class IUiElement;
class IUiControlsFactory;
}  // namespace Afire::Ui

namespace Afire::Editor {

struct InspectorSliderBinding {
    Ui::ISlider* slider = nullptr;
};

/** Small helpers for consistent inspector rows. */
class InspectorUiBuilder final {
public:
    static void AddSectionHeader(Ui::IUiElement& parent, Ui::IUiControlsFactory& factory, const char* title);
    static void AddMutedLabel(Ui::IUiElement& parent, Ui::IUiControlsFactory& factory, const char* text);
    static InspectorSliderBinding& AddSlider(
            Array<InspectorSliderBinding>& bindings,
            Ui::IUiElement& parent,
            Ui::IUiControlsFactory& factory,
            const char* id,
            const char* label,
            float value,
            float minValue,
            float maxValue,
            void (*onChanged)(void* userData, float value),
            void* userData);
    static void SetSliderValue(Ui::ISlider* slider, float value) noexcept;
    static void SetVisible(Ui::IUiElement* element, bool visible) noexcept;
};

}  // namespace Afire::Editor
