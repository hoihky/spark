#include "afire/forge/ForgeManifold.hpp"

#include "afire/forge/ForgeUv.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/scene/mesh/MeshSubmesh.hpp"

#include "manifold/manifold.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace Afire {
namespace {

void RecomputeSmoothNormals(Mesh& mesh) {
    Array<Mesh::Vertex>& verts = mesh.GetVertices();
    const Array<std::uint32_t>& inds = mesh.GetIndices();
    for (std::size_t i = 0; i < verts.GetSize(); ++i) {
        verts[i].normal = Vector3::Zero;
    }
    for (std::size_t t = 0; t + 2 < inds.GetSize(); t += 3) {
        const std::uint32_t i0 = inds[t];
        const std::uint32_t i1 = inds[t + 1];
        const std::uint32_t i2 = inds[t + 2];
        if (i0 >= verts.GetSize() || i1 >= verts.GetSize() || i2 >= verts.GetSize()) {
            continue;
        }
        const Vector3 e1 = verts[i1].position - verts[i0].position;
        const Vector3 e2 = verts[i2].position - verts[i0].position;
        const Vector3 fn = Vector3::Cross(e1, e2);
        verts[i0].normal = verts[i0].normal + fn;
        verts[i1].normal = verts[i1].normal + fn;
        verts[i2].normal = verts[i2].normal + fn;
    }
    for (std::size_t i = 0; i < verts.GetSize(); ++i) {
        if (verts[i].normal.LengthSquared() > 1.0e-12F) {
            verts[i].normal = verts[i].normal.Normalized();
        } else {
            verts[i].normal = Vector3::UnitY;
        }
    }
}

[[nodiscard]] manifold::mat3x4 Mat3x4FromAfire(const Matrix4& m) {
    // Afire Matrix4 is column-major 4x4; Manifold mat3x4 is 3x4 affine (columns).
    return manifold::mat3x4{
            {m.m[0], m.m[1], m.m[2]},
            {m.m[4], m.m[5], m.m[6]},
            {m.m[8], m.m[9], m.m[10]},
            {m.m[12], m.m[13], m.m[14]},
    };
}

[[nodiscard]] Mesh MeshGLToAfireMesh(const manifold::MeshGL& gl) {
    Mesh mesh{Utf8String("forge_manifold")};
    const std::size_t vertCount = static_cast<std::size_t>(gl.NumVert());
    const std::size_t prop = static_cast<std::size_t>(gl.numProp);
    for (std::size_t i = 0; i < vertCount; ++i) {
        Mesh::Vertex v{};
        v.position = {
                gl.vertProperties[i * prop + 0],
                gl.vertProperties[i * prop + 1],
                gl.vertProperties[i * prop + 2],
        };
        mesh.AddVertex(v);
    }
    const std::size_t triCount = static_cast<std::size_t>(gl.NumTri());
    for (std::size_t t = 0; t < triCount; ++t) {
        mesh.AddTriangle(gl.triVerts[t * 3 + 0], gl.triVerts[t * 3 + 1], gl.triVerts[t * 3 + 2]);
    }
    if (mesh.GetVertices().IsEmpty() || mesh.GetIndices().IsEmpty()) {
        return Mesh::CreateUnitCube();
    }
    RecomputeSmoothNormals(mesh);
    ApplyForgeUvProjection(mesh, ForgeUvMode::Box);
    MeshSubmesh sub{};
    sub.indexOffset = 0;
    sub.indexCount = static_cast<std::uint32_t>(mesh.GetIndices().GetSize());
    mesh.GetSubmeshes().PushBack(sub);
    return mesh;
}

[[nodiscard]] manifold::MeshGL AfireMeshToMeshGL(const Mesh& mesh) {
    manifold::MeshGL out{};
    out.numProp = 3;
    const auto& verts = mesh.GetVertices();
    const auto& inds = mesh.GetIndices();
    out.vertProperties.resize(verts.GetSize() * 3);
    for (std::size_t i = 0; i < verts.GetSize(); ++i) {
        out.vertProperties[i * 3 + 0] = verts[i].position.x;
        out.vertProperties[i * 3 + 1] = verts[i].position.y;
        out.vertProperties[i * 3 + 2] = verts[i].position.z;
    }
    out.triVerts.resize(inds.GetSize());
    for (std::size_t i = 0; i < inds.GetSize(); ++i) {
        out.triVerts[i] = inds[i];
    }
    out.Merge();
    return out;
}

[[nodiscard]] manifold::Manifold ManifoldFromAfireMesh(const Mesh& mesh) {
    manifold::MeshGL gl = AfireMeshToMeshGL(mesh);
    return manifold::Manifold(gl);
}

[[nodiscard]] manifold::OpType OpFromForge(ForgeSdfOp op) {
    switch (op) {
        case ForgeSdfOp::Difference:
            return manifold::OpType::Subtract;
        case ForgeSdfOp::Intersection:
            return manifold::OpType::Intersect;
        case ForgeSdfOp::Union:
        default:
            return manifold::OpType::Add;
    }
}

/** Prefer Manifold native solids — Afire graphics meshes are often non-watertight for CSG. */
[[nodiscard]] manifold::Manifold ManifoldFromLeaf(const ForgeSdfNode& node) {
    manifold::Manifold solid;
    switch (node.op) {
        case ForgeSdfOp::Box:
            solid = manifold::Manifold::Cube(
                    {node.size.x, node.size.y, node.size.z}, true);
            break;
        case ForgeSdfOp::Sphere:
            solid = manifold::Manifold::Sphere(static_cast<double>(node.radius), 0);
            break;
        case ForgeSdfOp::Cylinder:
            solid = manifold::Manifold::Cylinder(
                    static_cast<double>(node.height),
                    static_cast<double>(node.radius),
                    static_cast<double>(node.radius),
                    0,
                    true);
            break;
        case ForgeSdfOp::Capsule: {
            const double r = static_cast<double>(node.radius);
            const double h = static_cast<double>(std::max(0.0F, node.height - 2.0F * node.radius));
            manifold::Manifold cyl = manifold::Manifold::Cylinder(h, r, r, 0, true);
            manifold::Manifold top = manifold::Manifold::Sphere(r, 0).Translate({0, h * 0.5, 0});
            manifold::Manifold bot = manifold::Manifold::Sphere(r, 0).Translate({0, -h * 0.5, 0});
            solid = cyl + top + bot;
            break;
        }
        case ForgeSdfOp::Cone:
            solid = manifold::Manifold::Cylinder(
                    static_cast<double>(node.height),
                    static_cast<double>(node.radius),
                    0.0,
                    0,
                    true);
            break;
        case ForgeSdfOp::Prism:
            solid = manifold::Manifold::Cylinder(
                    static_cast<double>(node.height),
                    static_cast<double>(node.radius),
                    static_cast<double>(node.radius),
                    std::max(3, node.sides),
                    true);
            break;
        default:
            solid = manifold::Manifold::Cube({1, 1, 1}, true);
            break;
    }
    // Apply leaf localToWorld if non-identity (primitives from makers usually identity;
    // transforms live in Transform nodes, but leaves can carry bake).
    const Matrix4& x = node.localToWorld;
    const bool identity =
            std::fabs(x.m[0] - 1.0F) < 1.0e-6F && std::fabs(x.m[5] - 1.0F) < 1.0e-6F &&
            std::fabs(x.m[10] - 1.0F) < 1.0e-6F && std::fabs(x.m[15] - 1.0F) < 1.0e-6F &&
            std::fabs(x.m[1]) < 1.0e-6F && std::fabs(x.m[2]) < 1.0e-6F && std::fabs(x.m[3]) < 1.0e-6F &&
            std::fabs(x.m[4]) < 1.0e-6F && std::fabs(x.m[6]) < 1.0e-6F && std::fabs(x.m[7]) < 1.0e-6F &&
            std::fabs(x.m[8]) < 1.0e-6F && std::fabs(x.m[9]) < 1.0e-6F && std::fabs(x.m[11]) < 1.0e-6F &&
            std::fabs(x.m[12]) < 1.0e-6F && std::fabs(x.m[13]) < 1.0e-6F && std::fabs(x.m[14]) < 1.0e-6F;
    if (!identity) {
        solid = solid.Transform(Mat3x4FromAfire(x));
    }
    return solid;
}

[[nodiscard]] manifold::Manifold ManifoldFromNode(const ForgeSdfNode& node) {
    switch (node.op) {
        case ForgeSdfOp::Box:
        case ForgeSdfOp::Sphere:
        case ForgeSdfOp::Cylinder:
        case ForgeSdfOp::Capsule:
        case ForgeSdfOp::Cone:
        case ForgeSdfOp::Prism:
            return ManifoldFromLeaf(node);
        case ForgeSdfOp::Transform: {
            if (!node.a) {
                return manifold::Manifold::Cube({1, 1, 1}, true);
            }
            return ManifoldFromNode(*node.a).Transform(Mat3x4FromAfire(node.localToWorld));
        }
        case ForgeSdfOp::Union:
        case ForgeSdfOp::Difference:
        case ForgeSdfOp::Intersection: {
            if (!node.a || !node.b) {
                return node.a ? ManifoldFromNode(*node.a) : manifold::Manifold::Cube({1, 1, 1}, true);
            }
            const manifold::Manifold left = ManifoldFromNode(*node.a);
            const manifold::Manifold right = ManifoldFromNode(*node.b);
            manifold::Manifold result = left.Boolean(right, OpFromForge(node.op));
            if (result.Status() != manifold::Manifold::Error::NoError || result.IsEmpty()) {
                return left;
            }
            return result;
        }
        default:
            return manifold::Manifold::Cube({1, 1, 1}, true);
    }
}

}  // namespace

Mesh BooleanMeshesManifold(const ForgeSdfOp op, const Mesh& a, const Mesh& b) {
    manifold::Manifold ma = ManifoldFromAfireMesh(a);
    manifold::Manifold mb = ManifoldFromAfireMesh(b);
    if (ma.Status() != manifold::Manifold::Error::NoError || ma.IsEmpty()) {
        return b;
    }
    if (mb.Status() != manifold::Manifold::Error::NoError || mb.IsEmpty()) {
        return a;
    }
    manifold::Manifold result = ma.Boolean(mb, OpFromForge(op));
    if (result.Status() != manifold::Manifold::Error::NoError || result.IsEmpty()) {
        return a;
    }
    return MeshGLToAfireMesh(result.GetMeshGL());
}

Mesh MeshFromSdfTreeManifold(const ForgeSdfNode& root) {
    manifold::Manifold solid = ManifoldFromNode(root);
    if (solid.Status() != manifold::Manifold::Error::NoError || solid.IsEmpty()) {
        return MeshFromAnalyticalSdfLeaf(root);
    }
    return MeshGLToAfireMesh(solid.GetMeshGL());
}

}  // namespace Afire
