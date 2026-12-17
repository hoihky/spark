#include "spark/scene/core/SceneEntityRef.hpp"

#include "spark/ecs/GameObject.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace Spark {

SceneEntityRef SceneEntityRef::FromObject(const GameObject& object) noexcept {
    return SceneEntityRef{object.GetHandle(), object.GetSceneInstanceId()};
}

GameObject* SceneEntityRef::TryResolve(GameWorld& world) const noexcept {
    return TryResolve(static_cast<const GameWorld&>(world));
}

GameObject* SceneEntityRef::TryResolve(const GameWorld& world) const noexcept {
    GameObject* object = world.TryResolve(handle);
    if (object == nullptr) {
        return nullptr;
    }
    if (expectedScene == kInvalidSceneInstanceId) {
        return object;
    }
    const SceneInstanceId objectScene = object->GetSceneInstanceId();
    if (objectScene == expectedScene || objectScene == kInvalidSceneInstanceId) {
        return object;
    }
    return nullptr;
}

}  // namespace Spark
