#pragma once

#include "spark/ecs/GameObject.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"

namespace Spark {

/**
 * When <c>activeInstance</c> is valid, only that scene instance is submitted for lighting/draws.
 * Objects with <c>kInvalidSceneInstanceId</c> are included when <c>includePersistentObjects</c> is true
 * (player rig, global UI entities).
 */
[[nodiscard]] inline bool SceneInstanceObjectVisible(
        const GameObject* object,
        const SceneInstanceId activeInstance,
        const bool includePersistentObjects) noexcept {
    if (object == nullptr) {
        return false;
    }
    if (activeInstance == kInvalidSceneInstanceId) {
        return true;
    }
    const SceneInstanceId objectInstance = object->GetSceneInstanceId();
    if (objectInstance == kInvalidSceneInstanceId) {
        return includePersistentObjects;
    }
    return objectInstance == activeInstance;
}

}  // namespace Spark