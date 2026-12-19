#pragma once

#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/level/LevelTransitionSpec.hpp"

namespace Afire {

class GameWorld;
class PhysicsQueryWorld3D;
class PhysicsSubsystem;
class SceneManager;

/** Post-load gameplay/physics setup for one map instance (layers, mesh colliders). */
class LevelMapRuntime final {
public:
    void FinalizeLoadedMap(
            GameWorld& world,
            PhysicsSubsystem& physics,
            const SceneInstanceId instanceId,
            SceneManager* scenes = nullptr) noexcept;

    void BindInstanceGameplayServices(
            GameWorld& world,
            PhysicsQueryWorld3D& queries,
            const SceneInstanceId instanceId,
            SceneManager& scenes) noexcept;

    /** Merges the first <c>LevelPresentationComponent</c> in the instance into <paramref name="spec"/>. */
    void ApplyPresentationFromMap(
            GameWorld& world,
            const SceneInstanceId instanceId,
            LevelTransitionSpec& spec) noexcept;
};

}  // namespace Afire