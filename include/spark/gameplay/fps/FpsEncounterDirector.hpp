#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"

namespace Spark {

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

}  // namespace Spark