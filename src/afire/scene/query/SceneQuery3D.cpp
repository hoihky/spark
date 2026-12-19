#include "afire/scene/query/SceneQuery3D.hpp"

#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/mesh/SkinnedMesh.hpp"

#include <algorithm>

namespace Afire {
namespace {

[[nodiscard]] bool ObjectAlreadyListed(const Array<GameObject*>& list, const GameObject* object) noexcept {
    for (std::size_t i = 0; i < list.GetSize(); ++i) {
        if (list[i] == object) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool SphereIntersectsAabb(
        const Vector3& center,
        const float radius,
        const Vector3& aabbMin,
        const Vector3& aabbMax) noexcept {
    const float cx = std::clamp(center.x, aabbMin.x, aabbMax.x);
    const float cy = std::clamp(center.y, aabbMin.y, aabbMax.y);
    const float cz = std::clamp(center.z, aabbMin.z, aabbMax.z);
    const float dx = center.x - cx;
    const float dy = center.y - cy;
    const float dz = center.z - cz;
    return dx * dx + dy * dy + dz * dz <= radius * radius + 1.0e-8F;
}

[[nodiscard]] bool TryGetWorldAabb(
        const GameObject& object,
        Vector3& outMin,
        Vector3& outMax) noexcept {
    const Matrix4 worldMatrix = object.GetWorldMatrix();
    Vector3 localMin{};
    Vector3 localMax{};
    bool haveLocal = false;

    if (const MeshComponent* mesh = object.GetComponent<MeshComponent>()) {
        if (const SharedPtr<Mesh>& m = mesh->GetMesh()) {
            haveLocal = m->TryComputeAxisAlignedBounds(localMin, localMax);
        }
    }
    if (!haveLocal) {
        if (const SkinnedMeshComponent* skinned = object.GetComponent<SkinnedMeshComponent>()) {
            if (const SharedPtr<SkinnedMesh>& m = skinned->GetMesh()) {
                const Array<SkinnedMesh::Vertex>& verts = m->GetVertices();
                if (!verts.IsEmpty()) {
                    localMin = verts[0].position;
                    localMax = verts[0].position;
                    for (std::size_t vi = 1; vi < verts.GetSize(); ++vi) {
                        const Vector3& p = verts[vi].position;
                        localMin.x = std::min(localMin.x, p.x);
                        localMin.y = std::min(localMin.y, p.y);
                        localMin.z = std::min(localMin.z, p.z);
                        localMax.x = std::max(localMax.x, p.x);
                        localMax.y = std::max(localMax.y, p.y);
                        localMax.z = std::max(localMax.z, p.z);
                    }
                    haveLocal = true;
                }
            }
        }
    }
    if (!haveLocal) {
        return false;
    }

    const Vector4 corners[8] = {
            worldMatrix * Vector4(localMin.x, localMin.y, localMin.z, 1.0F),
            worldMatrix * Vector4(localMax.x, localMin.y, localMin.z, 1.0F),
            worldMatrix * Vector4(localMin.x, localMax.y, localMin.z, 1.0F),
            worldMatrix * Vector4(localMax.x, localMax.y, localMin.z, 1.0F),
            worldMatrix * Vector4(localMin.x, localMin.y, localMax.z, 1.0F),
            worldMatrix * Vector4(localMax.x, localMin.y, localMax.z, 1.0F),
            worldMatrix * Vector4(localMin.x, localMax.y, localMax.z, 1.0F),
            worldMatrix * Vector4(localMax.x, localMax.y, localMax.z, 1.0F),
    };
    outMin = {corners[0].x, corners[0].y, corners[0].z};
    outMax = outMin;
    for (std::size_t i = 1; i < 8; ++i) {
        outMin.x = std::min(outMin.x, corners[i].x);
        outMin.y = std::min(outMin.y, corners[i].y);
        outMin.z = std::min(outMin.z, corners[i].z);
        outMax.x = std::max(outMax.x, corners[i].x);
        outMax.y = std::max(outMax.y, corners[i].y);
        outMax.z = std::max(outMax.z, corners[i].z);
    }
    return true;
}

}  // namespace

bool SceneQuery3D::Raycast(
        GameWorld& world,
        const SceneRay& ray,
        SceneRaycastHit& outHit,
        const SceneRaycastOptions& sceneOptions,
        const PhysicsQueryFilter3D& physicsFilter,
        GameObject* ignoreDynamic) const {
    return raycast.RaycastClosest(world, ray, outHit, sceneOptions, physicsFilter, ignoreDynamic);
}

void SceneQuery3D::OverlapSphere(
        GameWorld& world,
        const Vector3& center,
        const float radius,
        Array<GameObject*>& outObjects,
        const SceneOverlapOptions& options,
        const PhysicsQueryFilter3D& physicsFilter,
        GameObject* ignoreDynamic) const {
    outObjects.Clear();
    if (radius < 0.0F) {
        return;
    }

    if (options.includeMeshBounds) {
        world.Entities().ForEachActive([&](GameObject* object) {
            if (object == nullptr || object == ignoreDynamic) {
                return;
            }
            if (!options.layerMask.Contains(object->GetLayer())) {
                return;
            }
            Vector3 aabbMin{};
            Vector3 aabbMax{};
            if (!TryGetWorldAabb(*object, aabbMin, aabbMax)) {
                return;
            }
            if (!SphereIntersectsAabb(center, radius, aabbMin, aabbMax)) {
                return;
            }
            if (!ObjectAlreadyListed(outObjects, object)) {
                outObjects.PushBack(object);
            }
        });
    }

    if (options.includePhysics && physicsQueries != nullptr) {
        Array<PhysicsQueryHit3D> staticHits{};
        Array<PhysicsQueryHitDynamic3D> dynamicHits{};
        physicsQueries->OverlapSphere(world, center, radius, physicsFilter, ignoreDynamic, staticHits, dynamicHits);
        for (std::size_t i = 0; i < staticHits.GetSize(); ++i) {
            GameObject* object = staticHits[i].owner;
            if (object == nullptr || object == ignoreDynamic) {
                continue;
            }
            if (!options.layerMask.Contains(object->GetLayer())) {
                continue;
            }
            if (!ObjectAlreadyListed(outObjects, object)) {
                outObjects.PushBack(object);
            }
        }
        for (std::size_t i = 0; i < dynamicHits.GetSize(); ++i) {
            GameObject* object = dynamicHits[i].owner;
            if (object == nullptr || object == ignoreDynamic) {
                continue;
            }
            if (!options.layerMask.Contains(object->GetLayer())) {
                continue;
            }
            if (!ObjectAlreadyListed(outObjects, object)) {
                outObjects.PushBack(object);
            }
        }
    }
}

}  // namespace Afire
