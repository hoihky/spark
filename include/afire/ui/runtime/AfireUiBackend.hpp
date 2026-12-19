#pragma once

#include "afire/ui/runtime/IUiBackend.hpp"
#include "afire/ui/core/UiInputRouter.hpp"
#include "afire/ui/afire/AfireUiControlsFactory.hpp"

namespace Afire::Ui {

class AfireUiBackend final : public IUiBackend {
public:
    AfireUiBackend();

    [[nodiscard]] UiBackendKind GetKind() const noexcept override { return UiBackendKind::AfireNative; }
    [[nodiscard]] IUiControlsFactory& GetControlsFactory() noexcept override { return controlsFactory; }

    void ProcessInput(
            GameWorld& world,
            IInput& input,
            int framebufferWidth,
            int framebufferHeight,
            float contentScaleX,
            float contentScaleY) override;

    void Paint(
            const GameWorld& world,
            SceneRenderParams& params,
            int framebufferWidth,
            int framebufferHeight) override;

    [[nodiscard]] bool WantsCaptureMouse() const noexcept override;
    [[nodiscard]] bool WantsCaptureKeyboard() const noexcept override;

private:
    AfireUiControlsFactory controlsFactory{};
    UiInputRouter inputRouter{};
};

}  // namespace Afire::Ui
