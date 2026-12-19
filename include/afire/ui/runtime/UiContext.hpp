#pragma once

#include "afire/ui/factory/IUiControlsFactory.hpp"
#include "afire/ui/runtime/UiFrameContext.hpp"

namespace Afire::Ui {

/**
 * Facade for one frame of UI construction: active factory + frame parameters.
 * Phase 1+ will expose tree builders; Phase 0 holds factory access only.
 */
struct UiContext {
    IUiControlsFactory* factory = nullptr;
    UiFrameContext frame{};
};

}  // namespace Afire::Ui
