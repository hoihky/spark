#include "afire/physics/2d/BroadPhase2D.hpp"

#include "afire/physics/2d/colliders/ColliderBakePipeline2D.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace Afire {

void BroadPhase2D::Rebuild(GameWorld& world, const float cellWorldSize) {
    ColliderBakePipeline2D::GetDefault().Rebuild(world, cellWorldSize, colliders, grid);
}

void BroadPhase2D::Clear() noexcept {
    colliders.Clear();
    grid.Clear();
}

}  // namespace Afire
