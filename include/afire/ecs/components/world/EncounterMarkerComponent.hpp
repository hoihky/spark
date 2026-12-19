#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameComponent.hpp"

namespace Afire {

/** Tags an entity as an encounter anchor (typically with <c>PerceptionSensorComponent</c>). */
class EncounterMarkerComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::EncounterMarker;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] const Utf8String& GetEncounterId() const noexcept { return encounterId; }
    void SetEncounterId(const char* id) noexcept { encounterId = Utf8String(id != nullptr ? id : ""); }

    void SetEnabled(const bool enabledIn) noexcept { enabled = enabledIn; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

private:
    Utf8String encounterId{"encounter"};
    bool enabled = true;
};

}  // namespace Afire