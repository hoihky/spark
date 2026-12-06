#pragma once

#include "spark/ecs/GameComponent.hpp"

namespace Spark {

class HealthComponent;

/** Range target / training dummy: regains health after a quiet period following damage. */
class ShootingTarget3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::ShootingTarget3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override;
    void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) override;

    void SetRegenDelaySeconds(float seconds) noexcept;
    [[nodiscard]] float GetRegenDelaySeconds() const noexcept { return regenDelaySeconds; }

    void SetEnabled(bool value) noexcept { enabled = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

private:
    void TryRegenHealth(GameObject& owner) noexcept;

    float regenDelaySeconds = 2.5F;
    float timeSinceDamage = 0.0F;
    bool pendingRegen = false;
    bool enabled = true;
};

}  // namespace Spark