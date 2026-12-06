#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Function.hpp"
#include "spark/ecs/GameComponent.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/physics/3d/PhysicsQueries3D.hpp"

#include <cstdint>

namespace Spark {

class GameObject;
class GameWorld;

enum class Projectile3DShape : std::uint8_t {
    Sphere = 0,
};

using Projectile3DHitCallback = Function<void(GameObject& projectile, GameObject& victim, float appliedDamage)>;

/** Kinematic 3D projectile (rockets, bolts). Bind queries via <c>BindQueries</c> for solid impacts. */
class Projectile3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::Projectile3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }
    [[nodiscard]] int UpdatePriority() const noexcept override { return 220; }

    void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) override;

    void BindQueries(PhysicsQueryWorld3D& queriesIn) noexcept { queries = &queriesIn; }

    void SetActive(bool value) noexcept { active = value; }
    [[nodiscard]] bool IsActive() const noexcept { return active; }

    void Activate(const Vector3& worldPosition, const Vector3& velocityIn, GameObject* instigatorIn) noexcept;
    void Deactivate() noexcept;

    void SetRadius(float value) noexcept;
    [[nodiscard]] float GetRadius() const noexcept { return radius; }

    void SetDamage(float value) noexcept { damage = value > 0.0F ? value : 0.0F; }
    [[nodiscard]] float GetDamage() const noexcept { return damage; }

    void SetLifetimeSeconds(float seconds) noexcept { lifetimeSeconds = seconds > 0.0F ? seconds : 0.0F; }
    [[nodiscard]] float GetLifetimeSeconds() const noexcept { return lifetimeSeconds; }

    void SetVelocity(const Vector3& value) noexcept { velocity = value; }
    [[nodiscard]] const Vector3& GetVelocity() const noexcept { return velocity; }

    void SetInstigator(GameObject* object) noexcept { instigator = object; }
    [[nodiscard]] GameObject* GetInstigator() const noexcept { return instigator; }

    void SetTargetFilter(const PhysicsQueryFilter3D& filter) noexcept { targetFilter = filter; }
    void SetSolidBlockFilter(const PhysicsQueryFilter3D& filter) noexcept { solidFilter = filter; }

    void SetBlockOnSolidHit(bool value) noexcept { blockOnSolidHit = value; }
    void SetDestroyOwnerOnDeactivate(bool value) noexcept { destroyOwnerOnDeactivate = value; }
    void SetDeactivateOnFirstHit(bool value) noexcept { deactivateOnFirstHit = value; }

    void SetOnHit(Projectile3DHitCallback callback) { onHit = MoveTemp(callback); }

private:
    void TickLifetime(GameObject& owner, float deltaSeconds) noexcept;
    void MoveOwner(GameObject& owner, float deltaSeconds) noexcept;
    void QueryAndApplyHits(GameObject& owner) noexcept;
    bool QuerySolidBlock(GameWorld& world, const Vector3& center) const noexcept;
    void MarkDeferredDestroy(GameObject& owner) noexcept;

    Projectile3DShape shape = Projectile3DShape::Sphere;
    Vector3 velocity{Vector3::Zero};
    float radius = 0.12F;
    float damage = 25.0F;
    float lifetimeSeconds = 4.0F;
    float ageSeconds = 0.0F;
    PhysicsQueryFilter3D targetFilter{};
    PhysicsQueryFilter3D solidFilter{};
    PhysicsQueryWorld3D* queries = nullptr;
    GameObject* instigator = nullptr;
    Array<GameObject*> hitVictims{};
    Projectile3DHitCallback onHit{};
    bool active = false;
    bool blockOnSolidHit = true;
    bool destroyOwnerOnDeactivate = false;
    bool deactivateOnFirstHit = true;
};

}  // namespace Spark