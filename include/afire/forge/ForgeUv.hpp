#pragma once

#include "afire/scene/mesh/Mesh.hpp"

#include <cstdint>

namespace Afire {

enum class ForgeUvMode : std::uint8_t {
    None = 0,
    Box,
    Cyl,
    Sphere,
};

/** Rewrite <c>TEXCOORD_0</c> on all vertices using the selected projection. */
void ApplyForgeUvProjection(Mesh& mesh, ForgeUvMode mode) noexcept;

}  // namespace Afire
