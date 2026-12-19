#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/ui/core/IUiElement.hpp"

namespace Afire::Ui {

class AfireUiControlsFactory;

/** Serializes common Afire UI widget trees for <c>UiCanvasComponent</c> scene snapshots. */
class UiWidgetSnapshot {
public:
    [[nodiscard]] static bool TryCaptureTree(const IUiElement* root, Utf8String& outPayload);
    [[nodiscard]] static UniquePtr<IUiElement> TryRestoreTree(const char* payload, AfireUiControlsFactory& factory);
};

}  // namespace Afire::Ui
