#pragma once

#include "spark/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/engine/IInput.hpp"
#include "spark/math/Quaternion.hpp"
#include "spark/scene/camera/FlyCamera.hpp"

namespace Spark {

/** Fly-cam and character-controller first-person locomotion on one pawn. */
class FpsPlayerLocomotion final {
public:
    enum class Mode : std::uint8_t {
        Fly = 0,
        CharacterController = 1,
    };

    void Bind(TransformComponent* feetTransform, CharacterController3DComponent* controller) noexcept;

    void ToggleMode() noexcept;
    void SnapTransformFromFly() noexcept;
    void SetFeetPose(const Vector3& feetPosition, const Quaternion& rotation) noexcept;
    void SyncEyeFromFeet() noexcept;
    void Simulate(IInput& input, float deltaSeconds) noexcept;

    [[nodiscard]] Mode GetMode() const noexcept { return mode; }
    [[nodiscard]] Vector3 GetEyePosition() const noexcept;
    [[nodiscard]] Vector3 GetForward() const noexcept;
    [[nodiscard]] Matrix4 ViewMatrix() const noexcept;

    float walkSpeedMps = 6.5F;
    float flySpeedMps = 8.0F;
    float eyeHeightM = 1.55F;
    float mouseSensitivity = 0.12F;

private:
    FlyCamera fly{};
    TransformComponent* transform = nullptr;
    CharacterController3DComponent* characterController = nullptr;
    Mode mode = Mode::CharacterController;
};

}  // namespace Spark