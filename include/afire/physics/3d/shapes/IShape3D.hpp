#pragma once

#include "afire/physics/3d/Collision3D.hpp"
#include "afire/physics/core/ContactManifold.hpp"
#include "afire/physics/core/Ray.hpp"
#include "afire/physics/3d/shapes/ShapeType3D.hpp"

namespace Afire {

/**
 * Polymorphic 3D collision shape. Concrete types live in <c>afire/physics/3d/shapes/</c>.
 */
class IShape3D {
public:
    virtual ~IShape3D() = default;

    [[nodiscard]] virtual ShapeType3D GetType() const noexcept = 0;
    [[nodiscard]] virtual CollisionAabb3 GetBounds() const noexcept = 0;

    [[nodiscard]] virtual bool Overlaps(const IShape3D& other) const = 0;
    [[nodiscard]] virtual bool OverlapsAabb(const CollisionAabb3& aabb) const = 0;
    [[nodiscard]] virtual bool OverlapsSphere(const Vector3& center, float radius) const = 0;
    [[nodiscard]] virtual bool Raycast(const Ray3D& ray, float& outDistance) const = 0;
    [[nodiscard]] virtual bool ComputeContact(const IShape3D& other, ContactManifold3D& out) const = 0;
};

}  // namespace Afire
