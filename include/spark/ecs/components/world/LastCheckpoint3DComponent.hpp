#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/ecs/GameComponent.hpp"
#include "spark/math/Quaternion.hpp"
#include "spark/math/Vector3.hpp"

namespace Spark {

/** Last activated checkpoint on a persistent player (map id + feet pose). */
class LastCheckpoint3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::LastCheckpoint3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] const Utf8String& GetCheckpointName() const noexcept { return checkpointName; }
    void SetCheckpointName(const char* name) noexcept {
        checkpointName = Utf8String(name != nullptr ? name : "");
    }

    [[nodiscard]] const Utf8String& GetMapPath() const noexcept { return mapPath; }
    void SetMapPath(const char* path) noexcept { mapPath = Utf8String(path != nullptr ? path : ""); }

    void SetFeetPose(const Vector3& position, const Quaternion& rotation) noexcept {
        feetPosition = position;
        feetRotation = rotation;
    }
    [[nodiscard]] const Vector3& GetFeetPosition() const noexcept { return feetPosition; }
    [[nodiscard]] const Quaternion& GetFeetRotation() const noexcept { return feetRotation; }

private:
    Utf8String checkpointName{};
    Utf8String mapPath{};
    Vector3 feetPosition{Vector3::Zero};
    Quaternion feetRotation{Quaternion::Identity};
};

}  // namespace Spark