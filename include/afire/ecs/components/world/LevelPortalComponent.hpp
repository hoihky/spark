#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameComponent.hpp"

namespace Afire {

/**
 * Map transition volume: pairs with <c>TriggerVolume3DComponent</c> for character overlap,
 * or <c>proximityRadiusM</c> for fly / no-trigger portals.
 */
class LevelPortalComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::LevelPortal;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] const Utf8String& GetDestinationScenePath() const noexcept { return destinationScenePath; }
    void SetDestinationScenePath(const char* path) noexcept {
        destinationScenePath = Utf8String(path != nullptr ? path : "");
    }

    [[nodiscard]] const Utf8String& GetSpawnName() const noexcept { return spawnName; }
    void SetSpawnName(const char* name) noexcept { spawnName = Utf8String(name != nullptr ? name : "Player"); }

    [[nodiscard]] float GetProximityRadiusM() const noexcept { return proximityRadiusM; }
    void SetProximityRadiusM(const float radius) noexcept { proximityRadiusM = radius > 0.01F ? radius : 2.8F; }

    void SetEnabled(const bool value) noexcept { enabled = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

    /**
     * When true, overlap alone does not transition — gameplay must call interact
     * (e.g. <c>InteractableComponent</c> + <c>world.Gameplay().InteractPress</c>).
     */
    void SetRequireInteract(const bool value) noexcept { requireInteract = value; }
    [[nodiscard]] bool GetRequireInteract() const noexcept { return requireInteract; }

private:
    Utf8String destinationScenePath{};
    Utf8String spawnName{"Player"};
    float proximityRadiusM = 2.8F;
    bool enabled = true;
    bool requireInteract = false;
};

}  // namespace Afire