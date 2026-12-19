#pragma once

#include "afire/core/UniquePtr.hpp"
#include "afire/ui/runtime/UiBackendKind.hpp"
#include "afire/ui/runtime/UiContext.hpp"

namespace Afire {

class GameWorld;
class IImGuiLayer;
class IInput;
class Scene;
class Window;
struct SceneRenderParams;

namespace Ui {

class IUiBackend;
class AfireUiBackend;
class DearImguiUiBackend;

/**
 * Facade for the new retained UI stack (<c>afire/ui/</c>).
 * Register backends once, then <c>SetActiveBackend</c> to swap Afire native vs Dear ImGui factories.
 */
class UiSystem {
public:
    static UiSystem& Get() noexcept;

    ~UiSystem();

    void BindImGuiLayer(IImGuiLayer* layer) noexcept;

    void RegisterAfireNativeBackend();
    void RegisterDearImguiBackend();

    void SetActiveBackend(UiBackendKind kind) noexcept;
    [[nodiscard]] UiBackendKind GetActiveBackend() const noexcept;
    [[nodiscard]] IUiBackend* GetActiveBackendPtr() noexcept;
    [[nodiscard]] const IUiBackend* GetActiveBackendPtr() const noexcept;

    void ProcessInput(
            GameWorld& world,
            IInput& input,
            int framebufferWidth,
            int framebufferHeight,
            float contentScaleX = 1.0F,
            float contentScaleY = 1.0F);

    void Paint(
            const GameWorld& world,
            SceneRenderParams& params,
            int framebufferWidth,
            int framebufferHeight);

    void OnEnginePreRender(Window& window, IInput& input, float deltaTimeSeconds);
    void OnEnginePostRender();

    /** Factory + frame parameters for building retained trees (Phase 1+). */
    [[nodiscard]] UiContext GetContext(const UiFrameContext& frame) noexcept;

private:
    UiSystem() = default;
    void EnsureDefaultBackends();

    UniquePtr<AfireUiBackend> afireNativeBackend;
    UniquePtr<DearImguiUiBackend> dearImguiBackend;
    IUiBackend* activeBackend = nullptr;
    UiBackendKind activeKind = UiBackendKind::AfireNative;
    IImGuiLayer* boundImGuiLayer = nullptr;
    bool afireNativeRegistered = false;
    bool dearImguiRegistered = false;
};

}  // namespace Ui
}  // namespace Afire
