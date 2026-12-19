#include "afire/ui/core/UiPointerState.hpp"

namespace Afire::Ui {

namespace {

UiPointerState gPointerState{};

}  // namespace

const UiPointerState& GetUiPointerState() noexcept {
    return gPointerState;
}

void SetUiPointerState(const UiPointerState& state) noexcept {
    gPointerState = state;
}

}  // namespace Afire::Ui
