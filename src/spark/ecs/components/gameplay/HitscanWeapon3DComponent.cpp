#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"

#include "spark/gameplay/Combat3D.hpp"
#include "spark/physics/3d/CollisionFilter3D.hpp"
#include "spark/scene/core/Scene.hpp"
#include "spark/scene/query/ScenePhysicsRaycast3D.hpp"
#include "spark/scene/query/SceneRaycast.hpp"
#include "spark/engine/IInput.hpp"

#include <GLFW/glfw3.h>
#include <algorithm>

namespace Spark {

void HitscanWeapon3DComponent::BindScene(Scene& sceneIn, PhysicsQueryWorld3D& queriesIn) noexcept {
    scene = &sceneIn;
    queries = &queriesIn;
}

void HitscanWeapon3DComponent::ResetAmmoFromCapacity() noexcept {
    ammoInMag = magCapacity;
    ammoReserve = reserveCapacity;
    fireCooldownRemaining = 0.0F;
    reloadTimer = 0.0F;
}

void HitscanWeapon3DComponent::RestoreAmmoState(const int ammoInMagazine, const int ammoInReserve) noexcept {
    ammoInMag = std::max(0, ammoInMagazine);
    ammoReserve = std::max(0, ammoInReserve);
}

void HitscanWeapon3DComponent::TickCooldowns(const float deltaSeconds) noexcept {
    if (fireCooldownRemaining > 0.0F) {
        fireCooldownRemaining = std::max(0.0F, fireCooldownRemaining - deltaSeconds);
    }
    if (reloadTimer > 0.0F) {
        reloadTimer = std::max(0.0F, reloadTimer - deltaSeconds);
        if (reloadTimer <= 0.0F && ammoInMag < magCapacity && ammoReserve > 0) {
            const int need = magCapacity - ammoInMag;
            const int load = std::min(need, ammoReserve);
            ammoInMag += load;
            ammoReserve -= load;
        }
    }
}

void HitscanWeapon3DComponent::TickReloadInput(IInput& input, const float deltaSeconds) noexcept {
    TickCooldowns(deltaSeconds);
    if (reloadTimer > 0.0F) {
        return;
    }
    if (input.IsKeyPressedThisFrame(GLFW_KEY_R) && ammoInMag < magCapacity && ammoReserve > 0) {
        reloadTimer = reloadSeconds;
    }
}

void HitscanWeapon3DComponent::GrantAmmo(const int magazineDelta, const int reserveDelta) noexcept {
    ammoInMag = std::min(magCapacity, ammoInMag + std::max(0, magazineDelta));
    ammoReserve = std::min(reserveCapacity, ammoReserve + std::max(0, reserveDelta));
}

bool HitscanWeapon3DComponent::TryFire(
        GameWorld& world,
        GameObject* instigator,
        const Vector3& origin,
        const Vector3& direction,
        Utf8String& outHitLabel,
        Vector3* outImpactWorld) noexcept {
    outHitLabel.Clear();
    if (outImpactWorld != nullptr) {
        *outImpactWorld = Vector3::Zero;
    }
    if (scene == nullptr || reloadTimer > 0.0F || fireCooldownRemaining > 0.0F) {
        return false;
    }
    if (ammoInMag <= 0) {
        outHitLabel = Utf8String("(empty)");
        return false;
    }

    ScenePhysicsRaycast3D raycaster{*scene};
    if (queries != nullptr) {
        raycaster.SetPhysicsQueries(queries);
    }

    SceneRay ray{};
    ray.origin = origin;
    ray.direction = direction.Normalized();
    ray.tMax = maxRangeM;

    SceneRaycastHit hit{};
    SceneRaycastOptions opts{};
    opts.pickRigidMeshes = true;
    opts.pickSkinnedMeshes = true;
    PhysicsQueryFilter3D filter{};
    filter.queryCategoryBits = CollisionFilter3D::DefaultCategory();
    filter.queryMaskBits = CollisionFilter3D::AllLayersMask();

    --ammoInMag;
    fireCooldownRemaining = fireCooldownSeconds;

    if (!raycaster.RaycastClosest(world, ray, hit, opts, filter, instigator)) {
        outHitLabel = Utf8String("(miss)");
        return true;
    }
    if (outImpactWorld != nullptr) {
        *outImpactWorld = hit.pointWorld;
    }
    float applied = 0.0F;
    if (hit.object != nullptr) {
        Combat3DTarget target{*hit.object};
        applied = target.ApplyDamage(instigator, damage);
        outHitLabel = hit.object->GetName();
    } else {
        outHitLabel = Utf8String("(hit)");
    }
    if (applied > 0.0F && outHitLabel.IsEmpty()) {
        outHitLabel = Utf8String("(damaged)");
    }
    return true;
}

}  // namespace Spark