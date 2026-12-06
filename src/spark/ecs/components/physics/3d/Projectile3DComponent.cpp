#include "spark/ecs/components/physics/3d/Projectile3DComponent.hpp"

#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/gameplay/Combat3D.hpp"
#include "spark/physics/3d/CollisionFilter3D.hpp"
#include "spark/scene/core/GameWorld.hpp"

#include <algorithm>
#include <cmath>

namespace Spark {

namespace {

bool ArrayContainsObject(const Array<GameObject*>& list, const GameObject* object) noexcept {
    for (std::size_t i = 0; i < list.GetSize(); ++i) {
        if (list[i] == object) {
            return true;
        }
    }
    return false;
}

}  // namespace

void Projectile3DComponent::SetRadius(const float value) noexcept {
    radius = std::max(0.02F, value);
}

void Projectile3DComponent::Activate(
        const Vector3& worldPosition,
        const Vector3& velocityIn,
        GameObject* instigatorIn) noexcept {
    active = true;
    ageSeconds = 0.0F;
    velocity = velocityIn;
    instigator = instigatorIn;
    hitVictims.Clear();
    if (GameObject* owner = GetOwner()) {
        if (TransformComponent* tr = owner->GetComponent<TransformComponent>()) {
            tr->SetTranslation(worldPosition);
        }
    }
}

void Projectile3DComponent::Deactivate() noexcept {
    active = false;
    velocity = Vector3::Zero;
    ageSeconds = 0.0F;
    hitVictims.Clear();
}

void Projectile3DComponent::MarkDeferredDestroy(GameObject& owner) noexcept {
    Deactivate();
    if (destroyOwnerOnDeactivate) {
        owner.GetWorld().DestroyGameObjectAtEndOfFrame(&owner);
    }
}

void Projectile3DComponent::TickLifetime(GameObject& owner, const float deltaSeconds) noexcept {
    ageSeconds += deltaSeconds;
    if (lifetimeSeconds > 0.0F && ageSeconds >= lifetimeSeconds) {
        MarkDeferredDestroy(owner);
    }
}

void Projectile3DComponent::MoveOwner(GameObject& owner, const float deltaSeconds) noexcept {
    TransformComponent* tr = owner.GetComponent<TransformComponent>();
    if (tr == nullptr) {
        return;
    }
    const Vector3 pos = tr->GetLocalTransform().translation;
    tr->SetTranslation(pos + velocity * deltaSeconds);
}

bool Projectile3DComponent::QuerySolidBlock(GameWorld& world, const Vector3& center) const noexcept {
    if (queries == nullptr) {
        return false;
    }
    PhysicsQueryFilter3D filter = solidFilter;
    if (filter.queryCategoryBits == 0) {
        filter.queryCategoryBits = CollisionFilter3D::LayerBit(PhysicsLayers3D::Environment);
        filter.queryMaskBits = CollisionFilter3D::AllLayersMask();
    }
    Array<PhysicsQueryHit3D> staticHits{};
    queries->OverlapSphereStatics(center, radius, filter, staticHits);
    for (std::size_t i = 0; i < staticHits.GetSize(); ++i) {
        GameObject* hitOwner = staticHits[i].owner;
        if (hitOwner == nullptr || hitOwner == instigator || hitOwner == GetOwner()) {
            continue;
        }
        return true;
    }
    Array<PhysicsQueryHitDynamic3D> dynamicHits{};
    queries->OverlapSphereDynamics(center, radius, filter, instigator, dynamicHits);
    for (std::size_t i = 0; i < dynamicHits.GetSize(); ++i) {
        GameObject* hitOwner = dynamicHits[i].owner;
        if (hitOwner == nullptr || hitOwner == instigator || hitOwner == GetOwner()) {
            continue;
        }
        return true;
    }
    (void)world;
    return false;
}

void Projectile3DComponent::QueryAndApplyHits(GameObject& owner) noexcept {
    const Vector3 center = owner.GetWorldMatrix().TranslationVector();
    GameWorld& world = owner.GetWorld();

    Array<CombatHurtboxOverlap> hurtboxHits{};
    CombatHurtboxSphereQuery hurtboxQuery{world};
    hurtboxQuery.SetFilter(targetFilter);
    hurtboxQuery.CollectOverlaps(center, radius, hurtboxHits);

    auto tryHit = [&](GameObject* victim) -> bool {
        if (victim == nullptr || victim == &owner || victim == instigator) {
            return false;
        }
        if (!victim->IsActiveInHierarchy() || ArrayContainsObject(hitVictims, victim)) {
            return false;
        }
        const float applied = Combat3DTarget{*victim}.ApplyDamage(instigator, damage);
        if (applied <= 0.0F) {
            return false;
        }
        hitVictims.PushBack(victim);
        if (onHit) {
            onHit(owner, *victim, applied);
        }
        return true;
    };

    bool anyHit = false;
    for (std::size_t i = 0; i < hurtboxHits.GetSize(); ++i) {
        if (tryHit(hurtboxHits[i].GetOwner())) {
            anyHit = true;
        }
    }

    if (queries != nullptr) {
        Array<PhysicsQueryHit3D> staticHits{};
        Array<PhysicsQueryHitDynamic3D> dynamicHits{};
        queries->OverlapSphere(world, center, radius, targetFilter, instigator, staticHits, dynamicHits);
        for (std::size_t i = 0; i < staticHits.GetSize(); ++i) {
            if (tryHit(staticHits[i].owner)) {
                anyHit = true;
            }
        }
        for (std::size_t i = 0; i < dynamicHits.GetSize(); ++i) {
            if (tryHit(dynamicHits[i].owner)) {
                anyHit = true;
            }
        }
    }

    if (anyHit && deactivateOnFirstHit) {
        MarkDeferredDestroy(owner);
    }
}

void Projectile3DComponent::OnUpdate(
        const FrameTiming& timing,
        GameObject& owner,
        IEngineContext& /*context*/) {
    if (!active) {
        return;
    }
    MoveOwner(owner, timing.deltaTimeSeconds);
    const Vector3 center = owner.GetWorldMatrix().TranslationVector();
    if (blockOnSolidHit && QuerySolidBlock(owner.GetWorld(), center)) {
        MarkDeferredDestroy(owner);
        return;
    }
    QueryAndApplyHits(owner);
    if (active) {
        TickLifetime(owner, timing.deltaTimeSeconds);
    }
}

}  // namespace Spark