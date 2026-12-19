#pragma once

#include "afire/engine/IGame.hpp"
#include "afire/core/UniquePtr.hpp"

namespace Afire {

/** Same interactive launcher + demos as the AfireDemo executable (3D, GUI, Sky, Particles). */
[[nodiscard]] UniquePtr<IGame> NewShellDemoGame();

}  // namespace Afire
