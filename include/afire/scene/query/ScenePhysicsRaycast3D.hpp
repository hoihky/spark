#pragma once

#include "afire/physics/3d/PhysicsQueries3D.hpp"
#include "afire/scene/query/SceneRaycast.hpp"

namespace Afire {

class GameWorld;
class Scene;

/**
 * Unified closest-hit raycast across render meshes (scene pick) and physics colliders.
 */
class ScenePhysicsRaycast3D {
public:
    explicit ScenePhysicsRaycast3D(const Scene& sceneIn) : scene(sceneIn) {}

    void SetPhysicsQueries(PhysicsQueryWorld3D* queriesIn) noexcept { physicsQueries = queriesIn; }

    [[nodiscard]] bool RaycastClosest(
            GameWorld& world,
            const SceneRay& ray,
            SceneRaycastHit& outHit,
            const SceneRaycastOptions& sceneOptions,
            const PhysicsQueryFilter3D& physicsFilter,
            GameObject* ignoreDynamic) const;

private:
    const Scene& scene;
    PhysicsQueryWorld3D* physicsQueries = nullptr;
};

}  // namespace Afire
