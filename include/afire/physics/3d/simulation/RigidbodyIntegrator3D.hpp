#pragma once

#include "afire/core/Array.hpp"
#include "afire/physics/3d/PhysicsWorld3D.hpp"
#include "afire/physics/3d/colliders/Collider3D.hpp"
#include "afire/physics/3d/colliders/DynamicBody3D.hpp"
#include "afire/physics/3d/SpatialHashGrid3D.hpp"

namespace Afire {

class GameWorld;

/**
 * Gravity, damping, two-phase translation CCD (static + relative dynamic), and orientation
 * integration for one substep.
 */
class RigidbodyIntegrator3D {
public:
    static void IntegrateSubstep(
            GameWorld& world,
            Array<DynamicBody3D>& bodies,
            float substepDt,
            const PhysicsWorld3DSettings& settings,
            const Array<Collider3D>& colliders,
            SpatialHashGrid3D& broadPhase,
            Array<std::uint32_t>& queryScratch) noexcept;
};

}  // namespace Afire
