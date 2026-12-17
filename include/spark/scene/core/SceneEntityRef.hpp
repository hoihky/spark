#pragma once

#include "spark/scene/core/EntityHandle.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"

namespace Spark {

class GameObject;
class GameWorld;

/**
 * Cross-scene weak reference: an <c>EntityHandle</c> plus an optional expected scene instance.
 * When <c>expectedScene</c> is set, resolve succeeds only if the live object is in that scene
 * or is persistent (<c>kInvalidSceneInstanceId</c>).
 */
class SceneEntityRef {
public:
    SceneEntityRef() noexcept = default;

    explicit SceneEntityRef(const EntityHandle handle) noexcept : handle(handle) {}

    SceneEntityRef(const EntityHandle handle, const SceneInstanceId expectedScene) noexcept
        : handle(handle), expectedScene(expectedScene) {}

    [[nodiscard]] static SceneEntityRef FromObject(const GameObject& object) noexcept;

    [[nodiscard]] EntityHandle GetHandle() const noexcept { return handle; }
    [[nodiscard]] SceneInstanceId GetExpectedScene() const noexcept { return expectedScene; }

    [[nodiscard]] bool IsNull() const noexcept { return handle.IsNull(); }
    [[nodiscard]] explicit operator bool() const noexcept { return !IsNull(); }

    [[nodiscard]] GameObject* TryResolve(GameWorld& world) const noexcept;
    [[nodiscard]] GameObject* TryResolve(const GameWorld& world) const noexcept;

private:
    EntityHandle handle{};
    SceneInstanceId expectedScene = kInvalidSceneInstanceId;
};

}  // namespace Spark
