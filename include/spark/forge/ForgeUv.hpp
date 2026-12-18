#pragma once

#include "spark/scene/mesh/Mesh.hpp"

#include <cstdint>

namespace Spark {

enum class ForgeUvMode : std::uint8_t {
    None = 0,
    Box,
    Cyl,
    Sphere,
};

/** Rewrite <c>TEXCOORD_0</c> on all vertices using the selected projection. */
void ApplyForgeUvProjection(Mesh& mesh, ForgeUvMode mode) noexcept;

}  // namespace Spark
