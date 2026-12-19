#include "afire/physics/3d/simulation/RigidbodyIntegrator3D.hpp"

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/physics/3d/colliders/Collider3D.hpp"
#include "afire/physics/3d/colliders/DynamicBody3D.hpp"
#include "afire/physics/3d/colliders/PhysicsCollider3DFilter.hpp"
#include "afire/physics/3d/simulation/CcdObstacleCatalog3D.hpp"
#include "afire/physics/3d/simulation/SweptCcd3D.hpp"
#include "afire/physics/3d/SpatialHashGrid3D.hpp"
#include "afire/physics/core/ColliderFilter.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <algorithm>
#include <cmath>

namespace Afire {

namespace {

void ApplyTranslationDeltaToBody(DynamicBody3D& body, const Vector3& delta) noexcept {
    Vector3 translation = body.tr->GetLocalTransform().translation;
    translation.x += delta.x;
    translation.y += delta.y;
    translation.z += delta.z;
    body.tr->SetTranslation(translation);
    body.collider.Translate(delta);
}

void ApplyLinearDamping(Vector3& v, const float dampingPerSec, const float dt) noexcept {
    if (dampingPerSec <= 0.0F) {
        return;
    }
    const float k = std::exp(-dampingPerSec * dt);
    v.x *= k;
    v.y *= k;
    v.z *= k;
}

void ApplyAngularDamping(Vector3& w, const float dampingPerSec, const float dt) noexcept {
    if (dampingPerSec <= 0.0F) {
        return;
    }
    const float k = std::exp(-dampingPerSec * dt);
    w.x *= k;
    w.y *= k;
    w.z *= k;
}

void IntegrateLocalOrientation(TransformComponent& tr, const Vector3& w, const float dt) noexcept {
    const float w2 = w.x * w.x + w.y * w.y + w.z * w.z;
    if (w2 < 1.0e-20F) {
        return;
    }
    Quaternion q = tr.GetLocalTransform().rotation.Normalized();
    const Quaternion wq{w.x, w.y, w.z, 0.0F};
    const Quaternion qDot = wq * q;
    const float halfDt = 0.5F * dt;
    const Quaternion dq{qDot.x * halfDt, qDot.y * halfDt, qDot.z * halfDt, qDot.w * halfDt};
    q = Quaternion{q.x + dq.x, q.y + dq.y, q.z + dq.z, q.w + dq.w}.Normalized();
    tr.SetRotation(q);
}

}  // namespace

void RigidbodyIntegrator3D::IntegrateSubstep(
        GameWorld& world,
        Array<DynamicBody3D>& bodies,
        const float substepDt,
        const PhysicsWorld3DSettings& settings,
        const Array<Collider3D>& colliders,
        SpatialHashGrid3D& broadPhase,
        Array<std::uint32_t>& queryScratch) noexcept {
    const std::size_t bodyCount = bodies.GetSize();
    Array<Vector3> plannedDeltas;
    Array<ColliderFilter> filters;
    Array<Vector3> angularVelocities;
    plannedDeltas.Resize(bodyCount);
    filters.Resize(bodyCount);
    angularVelocities.Resize(bodyCount);

    // Phase 1: integrate velocities and freeze start-of-substep collider / filter / planned delta.
    for (std::size_t bi = 0; bi < bodyCount; ++bi) {
        DynamicBody3D& body = bodies[bi];
        Vector3 v = body.rb->GetVelocity();
        v.y += settings.gravityY * body.rb->GetGravityScale() * substepDt;
        v.y = std::clamp(v.y, -settings.maxFallSpeed, settings.maxFallSpeed);
        ApplyLinearDamping(v, body.rb->GetLinearDamping(), substepDt);
        body.rb->SetVelocity(v);

        Vector3 w = body.rb->GetAngularVelocity();
        ApplyAngularDamping(w, body.rb->GetAngularDamping(), substepDt);
        body.rb->SetAngularVelocity(w);
        angularVelocities[bi] = w;

        RefreshDynamicBody3D(body);
        plannedDeltas[bi] = {v.x * substepDt, v.y * substepDt, v.z * substepDt};
        filters[bi] = body.obj != nullptr ? PhysicsCollider3DFilter::Resolve(*body.obj) : ColliderFilter{};
    }

    CcdObstacleCatalog3D obstacleCatalog{};
    obstacleCatalog.RebuildFromDynamicBodies(bodies, plannedDeltas, filters);
    if (settings.ccdAgainstCharacterControllers) {
        obstacleCatalog.AppendCharacterControllers(world, substepDt);
    }

    // Phase 2: apply CCD-clamped translations using a consistent relative-motion obstacle set.
    for (std::size_t bi = 0; bi < bodyCount; ++bi) {
        DynamicBody3D& body = bodies[bi];
        const Vector3& planned = plannedDeltas[bi];
        const Vector3 track0 = body.collider.GetTrackingPoint();
        const Vector3 track1{track0.x + planned.x, track0.y + planned.y, track0.z + planned.z};

        float lambda = 1.0F;
        if (body.rb->GetContinuousCollision()) {
            lambda = SweptCcd3D::ComputeTranslationLambdaAgainstStatics(
                    body.collider,
                    track0,
                    track1,
                    settings.sweptStaticCcdBinaryIterations,
                    colliders,
                    broadPhase,
                    queryScratch);
            const float lambdaDynamic = SweptCcd3D::ComputeTranslationLambdaAgainstObstacles(
                    body.collider,
                    track0,
                    track1,
                    settings.sweptDynamicCcdBinaryIterations,
                    obstacleCatalog,
                    body.obj,
                    filters[bi]);
            lambda = std::min(lambda, lambdaDynamic);
        }

        const Vector3 trackSafe{
                track0.x + (track1.x - track0.x) * lambda,
                track0.y + (track1.y - track0.y) * lambda,
                track0.z + (track1.z - track0.z) * lambda};
        ApplyTranslationDeltaToBody(body, {trackSafe.x - track0.x, trackSafe.y - track0.y, trackSafe.z - track0.z});
        IntegrateLocalOrientation(*body.tr, angularVelocities[bi], substepDt);
    }
}

}  // namespace Afire
