#include "afire/physics/2d/simulation/JointSolver2D.hpp"

#include "afire/physics/PhysicsJoints.hpp"
#include "afire/physics/2d/PhysicsWorld2D.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <algorithm>

namespace Afire {

void JointSolver2D::Solve(GameWorld& world, const PhysicsWorld2DSettings& settings) noexcept {
    const int jIters = std::max(0, settings.jointIterations);
    for (int j = 0; j < jIters; ++j) {
        const float scale = 1.0F / static_cast<float>(std::max(1, jIters));
        SolveDistanceJoints2D(world, scale);
        SolveHingeJoints2D(world, scale);
    }
}

}  // namespace Afire
