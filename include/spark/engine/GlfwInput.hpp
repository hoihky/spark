#pragma once

#include "spark/engine/IInput.hpp"

#include <GLFW/glfw3.h>

#include <functional>

struct GLFWwindow;

namespace Spark {

class Window;

/** GLFW-backed <c>IInput</c> (Adapter). Lives in the engine module, not tied to <c>Engine::Impl</c>. */
class GlfwInput final : public IInput {
public:
    explicit GlfwInput(GLFWwindow* window);

    void WireToWindow(Window& win);
    void BeginFrame();

    /** Notified when cursor capture changes (e.g. restore ImGui GLFW hooks when released). */
    void SetPlatformInputPassthroughCallback(std::function<void(bool passthrough)> callback);

    [[nodiscard]] bool IsKeyDown(int keyCode) const override;
    [[nodiscard]] bool IsKeyPressedThisFrame(int keyCode) const override;
    [[nodiscard]] float GetMouseDeltaX() const override;
    [[nodiscard]] float GetMouseDeltaY() const override;
    [[nodiscard]] bool IsMouseButtonDown(int button) const override;
    [[nodiscard]] bool IsMouseButtonPressedThisFrame(int button) const override;
    [[nodiscard]] bool IsMouseButtonReleasedThisFrame(int button) const override;
    void GetCursorFramebufferPixels(float& outX, float& outY, int drawableWidth, int drawableHeight) const override;
    void SetCursorCaptured(bool capture) override;
    [[nodiscard]] bool IsCursorCaptured() const override;
    [[nodiscard]] float GetScrollDeltaY() const override;
    [[nodiscard]] bool TryGetClipboardUtf8(Utf8String& out) const override;
    void SetClipboardUtf8(const Utf8String& text) const override;
    void DrainTypedCodepoints(Array<std::uint32_t>& outCodepoints) override;

    [[nodiscard]] bool IsGamepadPresent() const override;
    [[nodiscard]] bool IsGamepadButtonDown(int gamepadButton) const override;
    [[nodiscard]] bool WasGamepadButtonPressedThisFrame(int gamepadButton) const override;
    [[nodiscard]] float GetGamepadAxis(int gamepadAxis) const override;

private:
    void Clear();
    void PollGamepad();

    GLFWwindow* window = nullptr;
    bool curr[GLFW_KEY_LAST + 1U]{};
    bool prev[GLFW_KEY_LAST + 1U]{};
    bool mouseCurr[GLFW_MOUSE_BUTTON_LAST + 1U]{};
    bool mousePrev[GLFW_MOUSE_BUTTON_LAST + 1U]{};
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
    double cursorXWin = 0.0;
    double cursorYWin = 0.0;
    float mouseDeltaX = 0.0F;
    float mouseDeltaY = 0.0F;
    bool cursorCaptured = false;
    double scrollAccumY = 0.0;
    float scrollDeltaThisFrame = 0.0F;
    Array<std::uint32_t> typedCodepoints{};
    bool gamepadPresent = false;
    unsigned char gamepadButtonsCurr[GLFW_GAMEPAD_BUTTON_LAST + 1U]{};
    unsigned char gamepadButtonsPrev[GLFW_GAMEPAD_BUTTON_LAST + 1U]{};
    float gamepadAxes[GLFW_GAMEPAD_AXIS_LAST + 1U]{};
    std::function<void(bool)> platformInputPassthroughCallback{};
};

}  // namespace Spark
