#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Optional.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/core/LayerMask.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"

namespace Afire {

class GameObject;
class GameWorld;

/**
 * Named per-object property overrides applied after a prefab finishes loading.
 * Fluent builder: select an object by name, then set fields; empty name targets instance roots.
 *
 * @code
 * PrefabOverrideMap overrides;
 * overrides.Object("Turret").SetTag("enemy").SetLayer(2).SetEnabled(true);
 * overrides.Object("").SetLocalPosition({10, 0, 0});  // all roots
 * options.overrides = &overrides;
 * @endcode
 */
class PrefabOverrideMap {
public:
    /** Selects (or creates) the override entry for <c>objectName</c>. Empty name = all roots. */
    PrefabOverrideMap& Object(const char* objectName);

    PrefabOverrideMap& SetTag(const char* tag);
    PrefabOverrideMap& SetLayer(LayerId layer);
    PrefabOverrideMap& SetEnabled(bool enabled);
    PrefabOverrideMap& SetLocalPosition(const Vector3& position);
    PrefabOverrideMap& SetLocalRotation(const Quaternion& rotation);

    [[nodiscard]] bool IsEmpty() const noexcept { return entries.IsEmpty(); }

    /** Applies all entries to objects belonging to <c>instanceId</c>. */
    void Apply(GameWorld& world, SceneInstanceId instanceId) const;

private:
    struct Entry {
        Utf8String objectName{};
        Optional<Utf8String> tag{};
        Optional<LayerId> layer{};
        Optional<bool> enabled{};
        Optional<Vector3> localPosition{};
        Optional<Quaternion> localRotation{};
    };

    void ApplyEntry(GameObject& object, const Entry& entry) const;

    Array<Entry> entries{};
    Entry* current = nullptr;
};

}  // namespace Afire
