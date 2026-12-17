#pragma once

#include "spark/scene/core/GameWorld.hpp"
#include "spark/core/HashMap.hpp"
#include "spark/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "spark/core/Function.hpp"
#include "spark/scene/serialization/SceneDocument.hpp"

namespace Spark {

class GameObject;

/** Captures ECS worlds into SceneDocument and writes text files. */
class SceneSerializer {
public:
    explicit SceneSerializer(const ComponentSnapshotRegistry& registry = ComponentSnapshotRegistry::Default());

    [[nodiscard]] SceneDocument Capture(
            const GameWorld& world,
            const SceneCaptureContext& ctx,
            const Function<bool(const GameObject*)>& includeEntity) const;

    [[nodiscard]] bool WriteToFile(const SceneDocument& document, const char* path) const;
    [[nodiscard]] bool WriteToString(const SceneDocument& document, Utf8String& out) const;

private:
    const ComponentSnapshotRegistry& registry;
};

/** Reads SceneDocument files and instantiates ECS entities. */
class SceneDeserializer {
public:
    explicit SceneDeserializer(const ComponentSnapshotRegistry& registry = ComponentSnapshotRegistry::Default());

    [[nodiscard]] bool ReadFromFile(const char* path, SceneDocument& out) const;
    [[nodiscard]] bool ReadFromString(const char* text, SceneDocument& out) const;

    /**
     * Creates GameObjects, restores components, then links parents.
     * Fail-closed: on any restore / parent-link failure, destroys every object created by
     * this call and returns false. Optional <c>ctx.outError</c> receives a clear reason.
     * Unknown component tags are skipped with a stderr warning (forward-compatible).
     */
    [[nodiscard]] bool Apply(
            const SceneDocument& document,
            GameWorld& world,
            const SceneApplyContext& ctx,
            HashMap<std::uint64_t, GameObject*>* outIdToObject = nullptr) const;

private:
    const ComponentSnapshotRegistry& registry;
};

}  // namespace Spark
