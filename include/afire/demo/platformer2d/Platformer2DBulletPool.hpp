#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Function.hpp"
#include "afire/demo/DemoFoundation.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/physics/2d/Projectile2DComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/physics/2d/PhysicsQueries2D.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace Afire::Platformer2D {

/**
 * Strategy object describing how a pooled projectile should look and move.
 * Player and enemy bullets reuse the same pool implementation with different profiles.
 */
struct BulletProfile {
    float speed = 10.0F;
    float halfW = 0.05F;
    float halfH = 0.03F;
    float drawScale = 0.4F;
    float lifetime = 3.6F;
    float damage = 1.0F;
    Afire::Vector4 baseTint{1.0F, 1.0F, 1.0F, 1.0F};
    bool additiveBlend = true;
    Afire::Projectile2DShape projectileShape = Afire::Projectile2DShape::Box;
    Afire::PhysicsQueryFilter2D targetFilter{};
    bool blockOnSolidHit = true;
};

/**
 * Object-pool of lightweight sprite bullets backed by <c>Projectile2DComponent</c> for motion and hits.
 */
class BulletPool final {
public:
    struct Slot {
        bool active = false;
        Afire::GameObject* go = nullptr;
        Afire::TransformComponent* tr = nullptr;
        Afire::SpriteComponent* spr = nullptr;
        Afire::Projectile2DComponent* projectile = nullptr;
        float cx = 0.0F;
        float cy = 0.0F;
        float age = 0.0F;
        BulletProfile profile{};
    };

    using TargetHitHandler = Afire::Function<void(Slot& slot, Afire::GameObject& victim, float appliedDamage)>;

    void Initialize(
            Afire::GameWorld& world,
            const Afire::SharedPtr<Afire::Texture2D>& texture,
            int capacity,
            int sortOrderBase,
            Afire::Utf8String debugNamePrefix,
            Afire::DemoRootCollection& roots);

    void Shutdown(Afire::GameWorld& world) noexcept;

    void SetTargetHitHandler(TargetHitHandler handler) { onTargetHit = Afire::MoveTemp(handler); }

    [[nodiscard]] bool TrySpawn(
            float originX,
            float originY,
            float dirX,
            float dirY,
            Afire::GameObject* instigator,
            const BulletProfile& profile) noexcept;

    void Tick(
            float deltaSeconds,
            Afire::IEngineContext& context,
            float cullMinX,
            float cullMaxX,
            float cullMinY,
            float cullMaxY) noexcept;

    void DeactivateAll() noexcept;

    static void DeactivateSlot(Slot& slot) noexcept;

    [[nodiscard]] Afire::Array<Slot>& Slots() noexcept { return slots; }
    [[nodiscard]] const Afire::Array<Slot>& Slots() const noexcept { return slots; }

private:
    void ApplyProfileToProjectile(Afire::Projectile2DComponent& projectile, const BulletProfile& profile) noexcept;
    void WireProjectileCallbacks(std::size_t slotIndex) noexcept;

    Afire::Array<Slot> slots{};
    TargetHitHandler onTargetHit{};
};

}  // namespace Afire::Platformer2D
