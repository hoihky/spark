#include "afire/config.hpp"
#include "afire/ui/imgui/ImGuiLayerFactory.hpp"

#include "afire/engine/IInput.hpp"
#include "afire/ui/imgui/IImGuiLayer.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/render/platform/Window.hpp"

namespace Afire {

#if AFIRE_ENABLE_IMGUI
UniquePtr<IImGuiLayer> CreateImGuiVulkanLayer();
#endif

namespace {

class ImGuiNullLayer final : public IImGuiLayer {
public:
    [[nodiscard]] bool IsAvailable() const noexcept override { return false; }
    [[nodiscard]] bool IsEnabled() const noexcept override { return false; }
    void SetEnabled(bool) noexcept override {}
    void InstallPlatformCallbacks(Window&) override {}
    void SetPlatformInputPassthrough(bool) noexcept override {}
    void BeginFrame(Window&, IInput&, const ImGuiFrameTiming&) override {}
    void EndFrame() override {}
    [[nodiscard]] bool WantsCaptureMouse() const noexcept override { return false; }
    [[nodiscard]] bool WantsCaptureKeyboard() const noexcept override { return false; }
};

}  // namespace

UniquePtr<IImGuiLayer> CreateImGuiLayer() {
#if AFIRE_ENABLE_IMGUI
    return CreateImGuiVulkanLayer();
#else
    return UniquePtr<IImGuiLayer>(new ImGuiNullLayer());
#endif
}

}  // namespace Afire
