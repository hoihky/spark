#pragma once

#include "afire/physics/core/ContactManifold.hpp"
#include "afire/physics/3d/shapes/IShape3D.hpp"

namespace Afire::ShapeContact3DDetail {

[[nodiscard]] bool OverlapPair(const IShape3D& a, const IShape3D& b) noexcept;
[[nodiscard]] bool ContactPair(const IShape3D& a, const IShape3D& b, ContactManifold3D& out) noexcept;

}  // namespace Afire::ShapeContact3DDetail
