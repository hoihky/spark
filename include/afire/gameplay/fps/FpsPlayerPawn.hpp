#pragma once

#include "afire/gameplay/fps/FpsPlayerLocomotion.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/core/EntityHandle.hpp"

namespace Afire {

class GameObject;
class GameWorld;
class TransformComponent;
class CharacterController3DComponent;
class HitscanWeapon3DComponent;

/** Persistent campaign player (invalid scene instance id). */
class FpsPlayerPawn final {
public:
    void SpawnPersistent(GameWorld& world) noexcept;
    void Destroy(GameWorld& world) noexcept;

    void Teleport(const Vector3& feetPosition, const Quaternion& rotation) noexcept;

    /** Resolves the live object; prefer this over caching a raw pointer across frames. */
    [[nodiscard]] GameObject* TryResolve(GameWorld& world) const noexcept;
    [[nodiscard]] EntityHandle GetHandle() const noexcept { return handle; }

    [[nodiscard]] FpsPlayerLocomotion& GetLocomotion() noexcept { return locomotion; }
    [[nodiscard]] const FpsPlayerLocomotion& GetLocomotion() const noexcept { return locomotion; }

    [[nodiscard]] HitscanWeapon3DComponent* GetWeapon() noexcept { return weapon; }
    [[nodiscard]] const HitscanWeapon3DComponent* GetWeapon() const noexcept { return weapon; }

private:
    EntityHandle handle{};
    TransformComponent* transform = nullptr;
    CharacterController3DComponent* controller = nullptr;
    HitscanWeapon3DComponent* weapon = nullptr;
    FpsPlayerLocomotion locomotion{};
};

}  // namespace Afire
