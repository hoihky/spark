#pragma once

#include "afire/physics/core/ContactManifold.hpp"
#include "afire/physics/2d/shapes/IShape2D.hpp"

namespace Afire::ShapeContact2DDetail {

[[nodiscard]] bool OverlapPair(const IShape2D& a, const IShape2D& b) noexcept;
[[nodiscard]] bool ContactPair(const IShape2D& a, const IShape2D& b, ContactManifold2D& out) noexcept;

}  // namespace Afire::ShapeContact2DDetail
