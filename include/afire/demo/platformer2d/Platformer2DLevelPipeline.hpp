#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/demo/DemoFoundation.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/core/spawn/SceneSpawn.hpp"

namespace Afire {

class GameObject;
class GameWorld;
class SceneLoadSession;

/** Outcome of loading the authored Kenney <c>sampleMap.tmx</c> level scene. */
struct Platformer2DLevelLoadResult {
    bool success = false;
    Utf8String message{};
    SceneInstanceId instanceId = kInvalidSceneInstanceId;
    GameObject* levelRoot = nullptr;
    SceneSpawnPose playerSpawnPose{};
};

/**
 * Loads <c>platformer_level.afirescene</c> (TMX map source only) and prepares tile collision + object spawn layers.
 * Object markers are seeded until a companion <c>.afiremap</c> ships (see product-path doc).
 */
class Platformer2DLevelPipeline final {
public:
    [[nodiscard]] static Platformer2DLevelLoadResult TryLoad(
            GameWorld& world,
            SceneLoadSession& session,
            DemoRootCollection& roots,
            const char* scenePath) noexcept;

    /**
     * Legacy platformer spawn table projected onto the map grid (platformer demo coordinates).
     * Product-path demos should place markers on walkable cells instead.
     */
    static void SeedLegacyPlatformerMarkers(GameObject& levelRoot) noexcept;

    static void EnsureGameplayAttachments(GameObject& levelRoot) noexcept;
};

}  // namespace Afire
