#pragma once

#include "spark/core/Array.hpp"
#include "spark/ecs/GameComponent.hpp"
#include "spark/scene/core/LayerMask.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"

namespace Spark {

class GameObject;

/**
 * Filter for world queries and selection. Default settings preserve legacy behavior for active objects
 * (inactive hierarchy nodes are skipped unless <c>includeInactive</c> is set).
 */
struct GameObjectQueryFilter {
    /** When false (default), objects inactive in the hierarchy are skipped. */
    bool includeInactive = false;
    /** When true, only root objects (no parent) are visited. */
    bool rootsOnly = false;
    /** When not <c>kInvalidSceneInstanceId</c>, only objects with this scene instance id match. */
    SceneInstanceId sceneInstanceId = kInvalidSceneInstanceId;
    /** When non-null, tag must match exactly (UTF-8). Use "" to match only untagged objects. */
    const char* tagEquals = nullptr;
    /** When not <c>Unknown</c>, object must have this component kind. */
    ComponentKind requiredComponent = ComponentKind::Unknown;
    /**
     * When not <c>All()</c>, object layer must be contained in this mask.
     * Default <c>All()</c> matches every layer (no layer restriction).
     */
    LayerMask layerMask = LayerMask::All();
};

/** Short builders for <c>GameObjectQueryFilter</c>. */
class QueryFilter final {
public:
    [[nodiscard]] static GameObjectQueryFilter ActiveOnly() noexcept { return {}; }

    [[nodiscard]] static GameObjectQueryFilter IncludeInactive() noexcept {
        GameObjectQueryFilter f{};
        f.includeInactive = true;
        return f;
    }

    [[nodiscard]] static GameObjectQueryFilter WithTag(const char* tag, bool includeInactive = false) noexcept {
        GameObjectQueryFilter f{};
        f.includeInactive = includeInactive;
        f.tagEquals = tag;
        return f;
    }

    [[nodiscard]] static GameObjectQueryFilter WithComponent(ComponentKind kind, bool includeInactive = false) noexcept {
        GameObjectQueryFilter f{};
        f.includeInactive = includeInactive;
        f.requiredComponent = kind;
        return f;
    }

    [[nodiscard]] static GameObjectQueryFilter RootsOnly(bool includeInactive = false) noexcept {
        GameObjectQueryFilter f{};
        f.includeInactive = includeInactive;
        f.rootsOnly = true;
        return f;
    }

    [[nodiscard]] static GameObjectQueryFilter ForScene(SceneInstanceId sceneId, bool includeInactive = false) noexcept {
        GameObjectQueryFilter f{};
        f.includeInactive = includeInactive;
        f.sceneInstanceId = sceneId;
        return f;
    }

    [[nodiscard]] static GameObjectQueryFilter WithLayer(LayerId layer, bool includeInactive = false) noexcept {
        GameObjectQueryFilter f{};
        f.includeInactive = includeInactive;
        f.layerMask = LayerMask::FromLayer(layer);
        return f;
    }

    [[nodiscard]] static GameObjectQueryFilter WithLayerMask(LayerMask mask, bool includeInactive = false) noexcept {
        GameObjectQueryFilter f{};
        f.includeInactive = includeInactive;
        f.layerMask = mask;
        return f;
    }
};

/** Ordered list of objects produced by <c>GameWorld::QueryGameObjects</c>. */
class GameObjectQueryResult {
public:
    void Clear() noexcept { objects.Clear(); }

    [[nodiscard]] std::size_t GetSize() const noexcept { return objects.GetSize(); }
    [[nodiscard]] bool IsEmpty() const noexcept { return objects.IsEmpty(); }
    [[nodiscard]] GameObject* GetFirst() const noexcept { return objects.IsEmpty() ? nullptr : objects[0]; }
    [[nodiscard]] GameObject* operator[](const std::size_t index) const noexcept { return objects[index]; }
    [[nodiscard]] const Array<GameObject*>& GetObjects() const noexcept { return objects; }

private:
    friend class GameWorld;
    friend class GameWorldEntityGraph;
    Array<GameObject*> objects;
};

[[nodiscard]] bool GameObjectPassesQueryFilter(const GameObject* object, const GameObjectQueryFilter& filter) noexcept;

namespace GameObjectQueryDetail {

template<typename T>
[[nodiscard]] bool HasComponent(const GameObject* object) noexcept;

}  // namespace GameObjectQueryDetail

template<typename... ComponentTypes>
[[nodiscard]] bool GameObjectHasAllComponents(const GameObject* object) noexcept {
    if constexpr (sizeof...(ComponentTypes) == 0) {
        return object != nullptr;
    }
    return object != nullptr && (GameObjectQueryDetail::HasComponent<ComponentTypes>(object) && ...);
}

}  // namespace Spark

#include "spark/ecs/GameObject.hpp"

namespace Spark::GameObjectQueryDetail {

template<typename T>
bool HasComponent(const GameObject* object) noexcept {
    return object != nullptr && object->GetComponent<T>() != nullptr;
}

}  // namespace Spark::GameObjectQueryDetail
