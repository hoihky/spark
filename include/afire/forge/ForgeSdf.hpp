#pragma once

#include "afire/core/SharedPtr.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/mesh/Mesh.hpp"

#include <cstdint>

namespace Afire {

enum class ForgeSdfOp : std::uint8_t {
    Box = 0,
    Cylinder,
    Sphere,
    Capsule,
    Cone,
    Prism,
    Union,
    Difference,
    Intersection,
    Transform,
};

struct ForgeSdfNode {
    ForgeSdfOp op = ForgeSdfOp::Box;
    Vector3 size{1.0F, 1.0F, 1.0F};  // box extents / generic params
    float radius = 0.5F;
    float height = 1.0F;
    int sides = 6;
    Matrix4 localToWorld{Matrix4::Identity};
    SharedPtr<ForgeSdfNode> a;
    SharedPtr<ForgeSdfNode> b;
};

[[nodiscard]] float EvalForgeSdf(const ForgeSdfNode& node, const Vector3& p) noexcept;

/** Rasterize SDF on a grid and extract a triangle mesh (surface nets; legacy fallback). */
[[nodiscard]] Mesh MeshFromForgeSdf(
        const ForgeSdfNode& root,
        float cellSize = 0.08F,
        int padCells = 2) noexcept;

/** Analytical mesh for a primitive SDF leaf (box/sphere/cyl/capsule/cone). */
[[nodiscard]] Mesh MeshFromAnalyticalSdfLeaf(const ForgeSdfNode& n);

[[nodiscard]] SharedPtr<ForgeSdfNode> MakeSdfBox(float sx, float sy, float sz);
[[nodiscard]] SharedPtr<ForgeSdfNode> MakeSdfCylinder(float r, float h);
[[nodiscard]] SharedPtr<ForgeSdfNode> MakeSdfSphere(float r);
[[nodiscard]] SharedPtr<ForgeSdfNode> MakeSdfCapsule(float r, float h);
[[nodiscard]] SharedPtr<ForgeSdfNode> MakeSdfCone(float r, float h);
[[nodiscard]] SharedPtr<ForgeSdfNode> MakeSdfPrism(int n, float r, float h);
[[nodiscard]] SharedPtr<ForgeSdfNode> MakeSdfBinary(
        ForgeSdfOp op, SharedPtr<ForgeSdfNode> a, SharedPtr<ForgeSdfNode> b);
[[nodiscard]] SharedPtr<ForgeSdfNode> MakeSdfTransformed(SharedPtr<ForgeSdfNode> child, const Matrix4& xform);

}  // namespace Afire
