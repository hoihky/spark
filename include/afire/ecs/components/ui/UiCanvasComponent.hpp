#pragma once

#include "afire/core/TypeTraits.hpp"
#include "afire/ecs/GameComponent.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/ui/core/IUiElement.hpp"
#include "afire/ui/core/UiTheme.hpp"
#include "afire/ui/core/UiTypes.hpp"

namespace Afire {

class IInput;

/**
 * ECS hook for a retained-mode UI tree built with <c>Afire::Ui::IUiElement</c>.
 * Input is routed by <c>UiInputRouter</c>; paint goes through <c>AfireUiRenderer</c> into
 * <c>SceneRenderParams</c> for the Vulkan screen UI pass.
 */
class UiCanvasComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::UiCanvas;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void SetSortOrder(int order) noexcept { sortOrder = order; }
    [[nodiscard]] int GetSortOrder() const noexcept { return sortOrder; }

    void SetCanvasEnabled(bool enabled) noexcept;
    [[nodiscard]] bool IsCanvasEnabled() const noexcept { return canvasEnabled; }

    template<typename T>
        requires DerivedFrom<T, Ui::IUiElement>
    void SetRoot(UniquePtr<T> element) {
        if (element) {
            root = UniquePtr<Ui::IUiElement>(static_cast<Ui::IUiElement*>(element.Release()));
        } else {
            root.Reset();
        }
    }

    [[nodiscard]] Ui::IUiElement* GetRoot() noexcept { return root.Get(); }
    [[nodiscard]] const Ui::IUiElement* GetRoot() const noexcept { return root.Get(); }

    void AdoptRoot(UniquePtr<Ui::IUiElement> element) noexcept { root = MoveTemp(element); }

    void ClearTransientPointerState() noexcept;
    void ClearKeyboardFocus() noexcept;
    void ApplyFocus(Ui::IUiElement* nextFocus) noexcept;

    void StepPointer(const Ui::UiFrameInput& frameInput, Ui::IUiElement* hitElement);
    void ProcessKeyFocus(IInput& input);

    void Paint(Ui::IUiRenderer& renderer) const;

    void SetTheme(Ui::UiTheme theme) noexcept { uiTheme = theme; }
    [[nodiscard]] const Ui::UiTheme& GetTheme() const noexcept { return uiTheme; }

    void SetModalInputCapture(bool capture) noexcept { modalInputCapture = capture; }
    [[nodiscard]] bool GetModalInputCapture() const noexcept { return modalInputCapture; }

    [[nodiscard]] Ui::IUiElement* GetHotElement() const noexcept { return hotElement; }
    [[nodiscard]] Ui::IUiElement* GetActivePressElement() const noexcept { return activePress; }
    [[nodiscard]] Ui::IUiElement* GetFocusElement() const noexcept { return focusElement; }

    [[nodiscard]] const Ui::UiFrameInput& GetLastFrameInput() const noexcept { return lastFrameInput; }

private:
    int sortOrder = 0;
    bool canvasEnabled = true;
    UniquePtr<Ui::IUiElement> root{};
    Ui::UiTheme uiTheme{Ui::UiTheme::ClassicMint()};

    Ui::IUiElement* hotElement = nullptr;
    Ui::IUiElement* activePress = nullptr;
    Ui::IUiElement* focusElement = nullptr;
    Ui::UiFrameInput lastFrameInput{};
    bool modalInputCapture = false;
};

}  // namespace Afire
