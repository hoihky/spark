#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/ecs/GameComponent.hpp"

namespace Spark {

/**
 * Activates a checkpoint when the player enters a 3D trigger on this entity.
 * Writes <c>LastCheckpoint3DComponent</c> on the visitor (adds if missing).
 */
class CheckpointVolume3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::CheckpointVolume3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override;

    void SetCheckpointName(const char* name) noexcept {
        checkpointName = Utf8String(name != nullptr ? name : "");
    }
    [[nodiscard]] const Utf8String& GetCheckpointName() const noexcept { return checkpointName; }

    void SetMapPath(const char* path) noexcept { mapPath = Utf8String(path != nullptr ? path : ""); }
    [[nodiscard]] const Utf8String& GetMapPath() const noexcept { return mapPath; }

    void SetEnabled(bool value) noexcept { enabled = value; }
    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }

private:
    Utf8String checkpointName{"Checkpoint"};
    Utf8String mapPath{};
    bool enabled = true;
};

}  // namespace Spark