#include "spark/ecs/components/gameplay/DamageZone3DComponent.hpp"

#include "spark/core/Array.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/gameplay/Combat3D.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/scene/core/GameWorld.hpp"

#include <algorithm>

namespace Spark {

void DamageZone3DComponent::SetRadius(const float value) noexcept {
    radius = std::max(0.1F, value);
}

void DamageZone3DComponent::OnUpdate(
        const FrameTiming& timing,
        GameObject& owner,
        IEngineContext& /*context*/) {
    if (!enabled || damagePerSecond <= 0.0F) {
        return;
    }
    ApplyDamageInVolume(owner, timing.deltaTimeSeconds);
}

void DamageZone3DComponent::ApplyDamageInVolume(GameObject& owner, const float deltaSeconds) noexcept {
    if (deltaSeconds <= 0.0F) {
        return;
    }

    const Matrix4 worldMatrix = owner.GetWorldMatrix();
    const Vector3 worldCenter = worldMatrix.TranslationVector() + localOffset;
    const float tickDamage = damagePerSecond * deltaSeconds;
    GameObject* damageInstigator = instigator != nullptr ? instigator : &owner;

    GameWorld& world = owner.GetWorld();
    CombatHurtboxSphereQuery query{world};
    query.SetFilter(targetFilter);

    Array<CombatHurtboxOverlap> overlaps{};
    query.CollectOverlaps(worldCenter, radius, overlaps);

    for (std::size_t i = 0; i < overlaps.GetSize(); ++i) {
        GameObject* victim = overlaps[i].GetOwner();
        if (victim == nullptr || victim == damageInstigator) {
            continue;
        }
        Combat3DTarget target{*victim};
        (void)target.ApplyDamage(damageInstigator, tickDamage);
    }
}

}  // namespace Spark