#pragma once

#include "afire/ui/runtime/UiBackendKind.hpp"

namespace Afire::Ui {

/**
 * Selects the active <c>afire/ui</c> backend (Afire native vs Dear ImGui retained controls).
 */
class UiToolkitSettings {
public:
    [[nodiscard]] static UiBackendKind GetPreferred() noexcept;
    static void SetPreferred(UiBackendKind kind) noexcept;

    /** When Dear ImGui is active, retained Afire controls skip router hit-testing (ImGui owns input). */
    [[nodiscard]] static bool ShouldProcessAfireUiInput() noexcept;

private:
    static UiBackendKind preferred;
};

}  // namespace Afire::Ui
