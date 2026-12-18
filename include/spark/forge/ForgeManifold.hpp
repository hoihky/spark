#pragma once

#include "spark/forge/ForgeSdf.hpp"
#include "spark/scene/mesh/Mesh.hpp"

namespace Spark {

/**
 * Convert Spark triangle meshes through Manifold for watertight CSG
 * (carve / keep). Fuse/join stay as vertex concat elsewhere.
 */
[[nodiscard]] Mesh MeshFromSdfTreeManifold(const ForgeSdfNode& root);

[[nodiscard]] Mesh BooleanMeshesManifold(ForgeSdfOp op, const Mesh& a, const Mesh& b);

}  // namespace Spark
