#pragma once

#include "afire/physics/core/ContactManifold.hpp"
#include "afire/physics/core/Ray.hpp"
#include "afire/physics/3d/shapes/IShape3D.hpp"

namespace Afire {

/** Pairwise narrow-phase dispatch for <c>IShape3D</c>. */
class NarrowPhase3D {
public:
    [[nodiscard]] static bool Overlap(const IShape3D& a, const IShape3D& b);
    [[nodiscard]] static bool ComputeContact(const IShape3D& a, const IShape3D& b, ContactManifold3D& out);
    [[nodiscard]] static bool Raycast(const IShape3D& shape, const Ray3D& ray, float& outDistance);
};

}  // namespace Afire
