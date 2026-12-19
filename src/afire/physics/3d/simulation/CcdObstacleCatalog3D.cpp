#include "afire/physics/3d/simulation/CcdObstacleCatalog3D.hpp"

#include "afire/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/physics/3d/colliders/DynamicCollider3D.hpp"
#include "afire/physics/3d/colliders/PhysicsCollider3DFilter.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <algorithm>
#include <cmath>

namespace Afire {
namespace {

void BuildCharacterControllerCollider(
        GameObject& owner,
        const CharacterController3DComponent& controller,
        DynamicCollider3D& outCollider) noexcept {
    DynamicCollider3DSim snapshot{};
    const Matrix4 worldMatrix = owner.GetWorldMatrix();
    const Vector3 localCenter = controller.GetCenterOffset();
    const Vector4 pc = worldMatrix * Vector4(localCenter.x, localCenter.y, localCenter.z, 1.0F);
    const float w = (std::fabs(pc.w) < 1.0e-8F) ? 1.0F : pc.w;
    snapshot.shape = DynamicCollider3DShape::Sphere;
    snapshot.sphereCenter = {pc.x / w, pc.y / w, pc.z / w};
    const float sx = std::sqrt(
            worldMatrix.m[0] * worldMatrix.m[0] + worldMatrix.m[1] * worldMatrix.m[1] +
            worldMatrix.m[2] * worldMatrix.m[2]);
    const float sy = std::sqrt(
            worldMatrix.m[4] * worldMatrix.m[4] + worldMatrix.m[5] * worldMatrix.m[5] +
            worldMatrix.m[6] * worldMatrix.m[6]);
    const float sz = std::sqrt(
            worldMatrix.m[8] * worldMatrix.m[8] + worldMatrix.m[9] * worldMatrix.m[9] +
            worldMatrix.m[10] * worldMatrix.m[10]);
    const float scale = std::max({sx, sy, sz});
    snapshot.sphereRadius = controller.GetRadius() * scale;
    RebuildDynamicCollider3DBounds(snapshot);
    outCollider = DynamicCollider3D::FromLegacySnapshot(snapshot);
}

[[nodiscard]] Vector3 CharacterControllerPlannedDelta(
        const CharacterController3DComponent& controller,
        const float substepDt) noexcept {
    const Vector3& velocity = controller.GetVelocity();
    const float speed2 = velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z;
    if (speed2 > 1.0e-8F) {
        return {velocity.x * substepDt, velocity.y * substepDt, velocity.z * substepDt};
    }
    const Vector3& move = controller.GetMoveInput();
    return {move.x * substepDt, 0.0F, move.z * substepDt};
}

}  // namespace

void CcdObstacleCatalog3D::RebuildFromDynamicBodies(
        const Array<DynamicBody3D>& bodies,
        const Array<Vector3>& plannedDeltas,
        const Array<ColliderFilter>& filters) noexcept {
    Clear();
    const std::size_t count = bodies.GetSize();
    if (plannedDeltas.GetSize() != count || filters.GetSize() != count) {
        return;
    }
    for (std::size_t i = 0; i < count; ++i) {
        if (filters[i].isTrigger) {
            continue;
        }
        if (!bodies[i].collider.IsValid()) {
            continue;
        }
        AddObstacle(CcdObstacle3D::Make(bodies[i].obj, bodies[i].collider, plannedDeltas[i], filters[i]));
    }
}

void CcdObstacleCatalog3D::AppendCharacterControllers(GameWorld& world, const float substepDt) noexcept {
    world.Entities().ForEachActive([&](GameObject* object) {
        if (object == nullptr) {
            return;
        }
        auto* controller = object->GetComponent<CharacterController3DComponent>();
        if (controller == nullptr || object->GetComponent<TransformComponent>() == nullptr) {
            return;
        }
        DynamicCollider3D collider{};
        BuildCharacterControllerCollider(*object, *controller, collider);
        if (!collider.IsValid()) {
            return;
        }
        ColliderFilter filter = PhysicsCollider3DFilter::Resolve(*object);
        filter.isTrigger = false;
        AddObstacle(CcdObstacle3D::Make(
                object, collider, CharacterControllerPlannedDelta(*controller, substepDt), filter));
    });
}

}  // namespace Afire
