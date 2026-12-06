#include "spark/gameplay/fps/FpsPlayerLocomotion.hpp"

#include "spark/math/Quaternion.hpp"

#include <GLFW/glfw3.h>
#include <cmath>

namespace Spark {

namespace {

Vector3 PlanarMoveFromInput(const IInput& input, const float yaw, const float speed) noexcept {
    float moveX = 0.0F;
    float moveZ = 0.0F;
    if (input.IsKeyDown(GLFW_KEY_W)) {
        moveZ += 1.0F;
    }
    if (input.IsKeyDown(GLFW_KEY_S)) {
        moveZ -= 1.0F;
    }
    if (input.IsKeyDown(GLFW_KEY_A)) {
        moveX -= 1.0F;
    }
    if (input.IsKeyDown(GLFW_KEY_D)) {
        moveX += 1.0F;
    }
    if (input.IsGamepadPresent()) {
        moveX += input.GetGamepadAxis(GLFW_GAMEPAD_AXIS_LEFT_X);
        moveZ -= input.GetGamepadAxis(GLFW_GAMEPAD_AXIS_LEFT_Y);
    }
    const float sy = std::sin(yaw);
    const float cy = std::cos(yaw);
    const Vector3 forward{sy, 0.0F, -cy};
    const Vector3 right = Vector3::Cross(forward, Vector3::UnitY).Normalized();
    Vector3 wish = forward * moveZ + right * moveX;
    const float len = wish.Length();
    if (len < 1.0e-4F) {
        return Vector3::Zero;
    }
    return wish * (speed / len);
}

}  // namespace

void FpsPlayerLocomotion::Bind(
        TransformComponent* feetTransform,
        CharacterController3DComponent* controller) noexcept {
    transform = feetTransform;
    characterController = controller;
}

void FpsPlayerLocomotion::ToggleMode() noexcept {
    if (mode == Mode::Fly) {
        mode = Mode::CharacterController;
        if (transform != nullptr) {
            fly.position = transform->GetLocalTransform().translation + Vector3{0.0F, eyeHeightM, 0.0F};
        }
        return;
    }
    SnapTransformFromFly();
    mode = Mode::Fly;
}

void FpsPlayerLocomotion::SetFeetPose(const Vector3& feetPosition, const Quaternion& rotation) noexcept {
    if (transform != nullptr) {
        transform->SetTranslation(feetPosition);
        transform->SetRotation(rotation);
    }
    fly.position = feetPosition + Vector3{0.0F, eyeHeightM, 0.0F};
    fly.pitch = 0.0F;
}

void FpsPlayerLocomotion::SyncEyeFromFeet() noexcept {
    if (transform != nullptr) {
        fly.position = transform->GetLocalTransform().translation + Vector3{0.0F, eyeHeightM, 0.0F};
    }
}

void FpsPlayerLocomotion::SnapTransformFromFly() noexcept {
    if (transform == nullptr) {
        return;
    }
    Vector3 pos = fly.position;
    pos.y -= eyeHeightM;
    transform->SetTranslation(pos);
}

Vector3 FpsPlayerLocomotion::GetEyePosition() const noexcept {
    if (mode == Mode::Fly) {
        return fly.position;
    }
    if (transform != nullptr) {
        return transform->GetLocalTransform().translation + Vector3{0.0F, eyeHeightM, 0.0F};
    }
    return fly.position;
}

Vector3 FpsPlayerLocomotion::GetForward() const noexcept {
    return fly.Forward();
}

Matrix4 FpsPlayerLocomotion::ViewMatrix() const noexcept {
    return Matrix4::LookAt(GetEyePosition(), GetEyePosition() + fly.Forward(), Vector3::UnitY);
}

void FpsPlayerLocomotion::Simulate(IInput& input, const float deltaSeconds) noexcept {
    fly.mouseSensitivity = mouseSensitivity;
    if (input.IsKeyPressedThisFrame(GLFW_KEY_V)) {
        ToggleMode();
    }
    if (input.IsCursorCaptured()) {
        fly.AddLook(input.GetMouseDeltaX(), input.GetMouseDeltaY());
    }

    if (mode == Mode::Fly) {
        fly.moveSpeed = flySpeedMps;
        fly.ProcessMovement(input, deltaSeconds);
        return;
    }

    if (characterController != nullptr) {
        characterController->SetMoveInput(PlanarMoveFromInput(input, fly.yaw, walkSpeedMps));
    }
}

}  // namespace Spark