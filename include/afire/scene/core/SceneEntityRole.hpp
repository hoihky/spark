#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"

namespace Afire {

class GameWorld;

/** High-level role of a serialized entity for editor/runtime binding. */
enum class SceneEntityRole : std::uint8_t {
    None = 0,
    Mesh,
    Light,
    SpawnPoint,
};

struct SceneEntityRoleInfo {
    SceneEntityRole role = SceneEntityRole::None;
    Utf8String meshAssetPath{};
};

/** Classifies <c>afire_scene_v4</c> entity records by component tags (Strategy). */
class SceneEntityRoleClassifier final {
public:
    [[nodiscard]] static SceneEntityRoleInfo Classify(const EntityRecord& entity) noexcept;
    static void SortObjectsById(Array<GameObject*>& objects) noexcept;
    [[nodiscard]] static Array<GameObject*> CollectInstanceObjects(
            const GameWorld& world,
            SceneInstanceId instanceId) noexcept;
};

}  // namespace Afire
