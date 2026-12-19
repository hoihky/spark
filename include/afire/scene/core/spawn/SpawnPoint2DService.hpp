#pragma once

#include "afire/scene/core/spawn/SceneSpawn2D.hpp"

namespace Afire {

class GameWorld;

/** Resolves <c>SpawnPoint2DComponent</c> poses from a live world (Strategy-style service). */
class SpawnPoint2DService final {
public:
    [[nodiscard]] SceneSpawnPose2D Resolve(const GameWorld& world, const char* spawnName) const noexcept;
};

}  // namespace Afire
