#pragma once

#include <cstdint>

namespace Afire::Ui {

/** Active UI implementation (Strategy). */
enum class UiBackendKind : std::uint8_t {
    /** Retained <c>IUiElement</c> trees painted via <c>AfireUiRenderer</c> / Vulkan screen UI pass. */
    AfireNative = 0,
    /** Dear ImGui retained controls (<c>AFIRE_ENABLE_IMGUI</c>). */
    DearImGui = 1,
};

}  // namespace Afire::Ui
