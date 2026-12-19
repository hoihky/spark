#pragma once

#include "afire/math/Vector3.hpp"

namespace Afire {

struct CharacterLocomotionState {
    Vector3 velocity{Vector3::Zero};
    bool grounded = false;
};

}  // namespace Afire
