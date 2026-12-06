#pragma once

#include "spark/ecs/GameComponent.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/volume/VolumeRegions.hpp"

namespace Spark {

/** Local reflection / IBL box collected at camera position during lit submit. */
class ReflectionProbeComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::ReflectionProbe;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] bool IsEnabled() const noexcept { return enabled; }
    void SetEnabled(const bool e) noexcept { enabled = e; }

    [[nodiscard]] VolumeShape GetShape() const noexcept { return shape; }
    void SetShape(const VolumeShape s) noexcept { shape = s; }

    [[nodiscard]] const Vector3& GetHalfExtents() const noexcept { return halfExtents; }
    void SetHalfExtents(const Vector3& e) noexcept { halfExtents = e; }

    [[nodiscard]] float GetIblIntensity() const noexcept { return iblIntensity; }
    void SetIblIntensity(const float v) noexcept { iblIntensity = v; }

    [[nodiscard]] float GetAmbientScale() const noexcept { return ambientScale; }
    void SetAmbientScale(const float v) noexcept { ambientScale = v; }

    [[nodiscard]] std::int32_t GetPriority() const noexcept { return priority; }
    void SetPriority(const std::int32_t p) noexcept { priority = p; }

    [[nodiscard]] std::int32_t GetEnvironmentLayer() const noexcept { return environmentLayer; }
    void SetEnvironmentLayer(const std::int32_t layer) noexcept { environmentLayer = layer; }

private:
    bool enabled = true;
    VolumeShape shape = VolumeShape::Box;
    Vector3 halfExtents{10.0F, 6.0F, 10.0F};
    float iblIntensity = 1.0F;
    float ambientScale = 1.0F;
    std::int32_t priority = 0;
    std::int32_t environmentLayer = -1;
};

}  // namespace Spark