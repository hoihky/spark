#include "afire/ui/runtime/AfireUiBackend.hpp"

#include "afire/ui/core/UiPointerState.hpp"
#include "afire/ui/core/AfireUiRenderer.hpp"
#include "afire/ui/runtime/UiScene.hpp"

namespace Afire::Ui {

AfireUiBackend::AfireUiBackend() = default;

void AfireUiBackend::ProcessInput(
        GameWorld& world,
        IInput& input,
        const int framebufferWidth,
        const int framebufferHeight,
        const float contentScaleX,
        const float contentScaleY) {
    inputRouter.Process(world, input, framebufferWidth, framebufferHeight, contentScaleX, contentScaleY);
}

void AfireUiBackend::Paint(
        const GameWorld& world,
        SceneRenderParams& params,
        const int framebufferWidth,
        const int framebufferHeight) {
    AfireUiRenderer renderer(params);
    PaintUiCanvases(world, renderer, framebufferWidth, framebufferHeight);
}

bool AfireUiBackend::WantsCaptureMouse() const noexcept {
    return GetUiPointerState().consumesGamePointer || GetUiPointerState().pointerOverUi;
}

bool AfireUiBackend::WantsCaptureKeyboard() const noexcept {
    return GetUiPointerState().consumesGamePointer;
}

}  // namespace Afire::Ui
