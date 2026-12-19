#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/serialization/IComponentSnapshotHandler.hpp"

namespace Afire {

class TilemapComponent;

/** Canonical sparse tilemap payload shared by scene snapshot handlers. */
class TilemapComponentSnapshot {
public:
    [[nodiscard]] static bool TryCapture(
            const TilemapComponent& tilemap,
            const GameObject& owner,
            const SceneCaptureContext& ctx,
            Utf8String& outPayload);

    [[nodiscard]] static bool TryRestore(
            GameObject& owner,
            const char* payload,
            GameWorld& world,
            const SceneApplyContext& ctx);
};

}  // namespace Afire
