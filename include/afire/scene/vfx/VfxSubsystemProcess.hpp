#pragma once

#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/vfx/VfxSubsystem.hpp"

namespace Afire {

/** Drains <c>VfxSubsystem</c> queues after component <c>OnUpdate</c> runs. */
inline void ProcessVfx(GameWorld& world) {
    world.GetVfxSubsystem().Process(world);
}

}  // namespace Afire
