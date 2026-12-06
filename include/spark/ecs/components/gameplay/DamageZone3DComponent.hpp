#pragma once

#include "spark/ecs/GameComponent.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/physics/3d/PhysicsQueries3D.hpp"

#include <cstdint>

namespace Spark {

class GameObject;

/** Spherical volume applying damage per second (lava, gas). Uses hurtbox overlap queries. */
class DamageZone3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::DamageZone3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] int UpdatePriority() const noexcept override { return 215; }

    void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) override;

    void SetEnabled(bool value) noexcept { enabled = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

    void SetLocalOffset(const Vector3& offset) noexcept { localOffset = offset; }
    [[nodiscard]] const Vector3& GetLocalOffset() const noexcept { return localOffset; }

    void SetRadius(float value) noexcept;
    [[nodiscard]] float GetRadius() const noexcept { return radius; }

    void SetDamagePerSecond(float value) noexcept { damagePerSecond = value > 0.0F ? value : 0.0F; }
    [[nodiscard]] float GetDamagePerSecond() const noexcept { return damagePerSecond; }

    void SetTargetFilter(const PhysicsQueryFilter3D& filter) noexcept { targetFilter = filter; }
    [[nodiscard]] const PhysicsQueryFilter3D& GetTargetFilter() const noexcept { return targetFilter; }

    void SetInstigator(GameObject* object) noexcept { instigator = object; }
    [[nodiscard]] GameObject* GetInstigator() const noexcept { return instigator; }

private:
    void ApplyDamageInVolume(GameObject& owner, float deltaSeconds) noexcept;

    Vector3 localOffset{Vector3::Zero};
    float radius = 2.0F;
    float damagePerSecond = 18.0F;
    PhysicsQueryFilter3D targetFilter{};
    GameObject* instigator = nullptr;
    bool enabled = true;
};

}  // namespace Spark