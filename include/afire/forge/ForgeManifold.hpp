#pragma once

#include "afire/forge/ForgeSdf.hpp"
#include "afire/scene/mesh/Mesh.hpp"

namespace Afire {

/**
 * Convert Afire triangle meshes through Manifold for watertight CSG
 * (carve / keep). Fuse/join stay as vertex concat elsewhere.
 */
[[nodiscard]] Mesh MeshFromSdfTreeManifold(const ForgeSdfNode& root);

[[nodiscard]] Mesh BooleanMeshesManifold(ForgeSdfOp op, const Mesh& a, const Mesh& b);

}  // namespace Afire
