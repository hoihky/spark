#include "afire/ui/runtime/UiSystem.hpp"

#include "afire/ui/runtime/DearImguiUiBackend.hpp"
#include "afire/ui/runtime/AfireUiBackend.hpp"

namespace Afire::Ui {

UiSystem& UiSystem::Get() noexcept {
    static UiSystem instance{};
    return instance;
}

UiSystem::~UiSystem() = default;

void UiSystem::BindImGuiLayer(IImGuiLayer* layer) noexcept {
    boundImGuiLayer = layer;
    if (dearImguiBackend != nullptr) {
        dearImguiBackend->BindImGuiLayer(layer);
    }
}

void UiSystem::RegisterAfireNativeBackend() {
    if (afireNativeRegistered) {
        return;
    }
    afireNativeBackend = MakeUnique<AfireUiBackend>();
    afireNativeRegistered = true;
    if (activeBackend == nullptr) {
        activeBackend = afireNativeBackend.Get();
        activeKind = UiBackendKind::AfireNative;
    }
}

void UiSystem::RegisterDearImguiBackend() {
    if (dearImguiRegistered) {
        return;
    }
    dearImguiBackend = MakeUnique<DearImguiUiBackend>(boundImGuiLayer);
    dearImguiRegistered = true;
}

void UiSystem::SetActiveBackend(const UiBackendKind kind) noexcept {
    EnsureDefaultBackends();
    if (kind == UiBackendKind::DearImGui) {
        if (!dearImguiRegistered) {
            RegisterDearImguiBackend();
        }
        if (dearImguiBackend != nullptr) {
            activeBackend = dearImguiBackend.Get();
            activeKind = UiBackendKind::DearImGui;
            return;
        }
    }
    if (afireNativeBackend != nullptr) {
        activeBackend = afireNativeBackend.Get();
        activeKind = UiBackendKind::AfireNative;
    }
}

UiBackendKind UiSystem::GetActiveBackend() const noexcept {
    return activeKind;
}

IUiBackend* UiSystem::GetActiveBackendPtr() noexcept {
    return activeBackend;
}

const IUiBackend* UiSystem::GetActiveBackendPtr() const noexcept {
    return activeBackend;
}

void UiSystem::ProcessInput(
        GameWorld& world,
        IInput& input,
        const int framebufferWidth,
        const int framebufferHeight,
        const float contentScaleX,
        const float contentScaleY) {
    EnsureDefaultBackends();
    if (activeBackend != nullptr) {
        activeBackend->ProcessInput(
                world, input, framebufferWidth, framebufferHeight, contentScaleX, contentScaleY);
    }
}

void UiSystem::Paint(
        const GameWorld& world,
        SceneRenderParams& params,
        const int framebufferWidth,
        const int framebufferHeight) {
    EnsureDefaultBackends();
    if (activeBackend != nullptr) {
        activeBackend->Paint(world, params, framebufferWidth, framebufferHeight);
    }
}

void UiSystem::OnEnginePreRender(Window& window, IInput& input, const float deltaTimeSeconds) {
    EnsureDefaultBackends();
    if (activeBackend != nullptr) {
        activeBackend->OnEnginePreRender(window, input, deltaTimeSeconds);
    }
}

void UiSystem::OnEnginePostRender() {
    EnsureDefaultBackends();
    if (activeBackend != nullptr) {
        activeBackend->OnEnginePostRender();
    }
}

UiContext UiSystem::GetContext(const UiFrameContext& frame) noexcept {
    UiContext ctx{};
    ctx.frame = frame;
    if (activeBackend != nullptr) {
        ctx.factory = &activeBackend->GetControlsFactory();
    }
    return ctx;
}

void UiSystem::EnsureDefaultBackends() {
    if (!afireNativeRegistered) {
        RegisterAfireNativeBackend();
    }
}

}  // namespace Afire::Ui
