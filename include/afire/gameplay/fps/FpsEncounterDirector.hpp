#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"

namespace Afire {

class GameObject;
class GameWorld;

/** Runs perception on map encounters and reports alert state for the HUD. */
class FpsEncounterDirector final {
public:
    void Tick(GameWorld& world, SceneInstanceId mapInstance, GameObject* player) noexcept;

    [[nodiscard]] const Utf8String& GetStatusLine() const noexcept { return statusLine; }

private:
    Utf8String statusLine{"idle"};
    int alertedTicks = 0;
};

}  // namespace Afire