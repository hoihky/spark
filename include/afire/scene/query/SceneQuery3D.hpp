#pragma once

#include "afire/core/Array.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/physics/3d/PhysicsQueries3D.hpp"
#include "afire/scene/core/LayerMask.hpp"
#include "afire/scene/query/ScenePhysicsRaycast3D.hpp"
#include "afire/scene/query/SceneRaycast.hpp"

namespace Afire {

class GameObject;
class GameWorld;
class Scene;

/**
 * Options for unified scene↔physics overlap queries.
 * Mesh-bound hits use drawable AABBs; physics hits use <c>PhysicsQueryWorld3D</c>.
 */
struct SceneOverlapOptions {
    bool includeMeshBounds = true;
    bool includePhysics = true;
    LayerMask layerMask = LayerMask::All();
};

/**
 * Unified 3D scene queries: closest raycast and sphere overlap across render meshes and
 * physics colliders. Prefer this over calling mesh pick and physics queries separately.
 */
class SceneQuery3D {
public:
    explicit SceneQuery3D(const Scene& sceneIn) : scene(sceneIn), raycast(sceneIn) {}

    void SetPhysicsQueries(PhysicsQueryWorld3D* queriesIn) noexcept {
        physicsQueries = queriesIn;
        raycast.SetPhysicsQueries(queriesIn);
    }

    [[nodiscard]] PhysicsQueryWorld3D* GetPhysicsQueries() const noexcept { return physicsQueries; }

    /**
     * Closest hit among mesh pick and physics raycast (same semantics as
     * <c>ScenePhysicsRaycast3D::RaycastClosest</c>).
     */
    [[nodiscard]] bool Raycast(
            GameWorld& world,
            const SceneRay& ray,
            SceneRaycastHit& outHit,
            const SceneRaycastOptions& sceneOptions = {},
            const PhysicsQueryFilter3D& physicsFilter = {},
            GameObject* ignoreDynamic = nullptr) const;

    /**
     * Collects unique <c>GameObject*</c> whose mesh AABB and/or physics body intersects the sphere.
     * Clears <c>outObjects</c> first. Deduplicates by object identity.
     */
    void OverlapSphere(
            GameWorld& world,
            const Vector3& center,
            float radius,
            Array<GameObject*>& outObjects,
            const SceneOverlapOptions& options = {},
            const PhysicsQueryFilter3D& physicsFilter = {},
            GameObject* ignoreDynamic = nullptr) const;

private:
    const Scene& scene;
    ScenePhysicsRaycast3D raycast;
    PhysicsQueryWorld3D* physicsQueries = nullptr;
};

}  // namespace Afire
