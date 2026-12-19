#pragma once

#include "afire/core/Array.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/prefab/PrefabOverrideMap.hpp"

namespace Afire {

class GameObject;
class SceneManager;

/** Options when placing a <c>.afirescene</c> prefab into a live world. */
struct PrefabInstantiateOptions {
    GameObject* parent = nullptr;
    Vector3 position{Vector3::Zero};
    Quaternion rotation = Quaternion::Identity;
    const char* assetsRoot = nullptr;
    bool additive = true;
    bool pumpUntilReady = true;
    /** Optional named overrides applied after the instance is ready (tag, layer, pose, …). */
    const PrefabOverrideMap* overrides = nullptr;
};

/** Result of a prefab instantiation (roots are top-level entities from the prefab file). */
struct PrefabInstantiateResult {
    SceneInstanceId instanceId = kInvalidSceneInstanceId;
    bool ready = false;
    Array<GameObject*> rootObjects{};
};

/**
 * Instantiates <c>.afirescene</c> prefabs through a <c>SceneManager</c> (instance Strategy).
 * Prefer <c>SceneManager::InstantiatePrefab</c> at call sites; this type encapsulates pose logic.
 */
class PrefabInstantiator final {
public:
    explicit PrefabInstantiator(SceneManager& inManager) noexcept : manager(inManager) {}

    [[nodiscard]] PrefabInstantiateResult Instantiate(
            const char* prefabPath,
            const PrefabInstantiateOptions& options = {}) const;

private:
    SceneManager& manager;
};

}  // namespace Afire
