#include "spark/forge/ForgeSdf.hpp"

#include "spark/math/Constants.hpp"
#include "spark/math/Vector4.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace Spark {
namespace {

[[nodiscard]] Vector3 TransformPoint(const Matrix4& m, const Vector3& p) noexcept {
    const Vector4 r = m * Vector4(p.x, p.y, p.z, 1.0F);
    const float w = (std::fabs(r.w) < 1.0e-8F) ? 1.0F : r.w;
    return {r.x / w, r.y / w, r.z / w};
}

[[nodiscard]] float SdBox(const Vector3& p, const Vector3& b) noexcept {
    const Vector3 q{std::fabs(p.x) - b.x * 0.5F, std::fabs(p.y) - b.y * 0.5F, std::fabs(p.z) - b.z * 0.5F};
    const Vector3 maxQ{std::max(q.x, 0.0F), std::max(q.y, 0.0F), std::max(q.z, 0.0F)};
    const float outside = maxQ.Length();
    const float inside = std::min(std::max(q.x, std::max(q.y, q.z)), 0.0F);
    return outside + inside;
}

[[nodiscard]] float SdCylinder(const Vector3& p, const float r, const float h) noexcept {
    const float dXZ = std::sqrt(p.x * p.x + p.z * p.z) - r;
    const float dY = std::fabs(p.y) - h * 0.5F;
    const float out = std::sqrt(std::max(dXZ, 0.0F) * std::max(dXZ, 0.0F) + std::max(dY, 0.0F) * std::max(dY, 0.0F));
    const float inn = std::min(std::max(dXZ, dY), 0.0F);
    return out + inn;
}

[[nodiscard]] float SdSphere(const Vector3& p, const float r) noexcept { return p.Length() - r; }

[[nodiscard]] float SdCapsule(const Vector3& p, const float r, const float h) noexcept {
    const float half = std::max(0.0F, h * 0.5F - r);
    Vector3 q = p;
    q.y -= std::clamp(p.y, -half, half);
    return q.Length() - r;
}

[[nodiscard]] float SdCone(const Vector3& p, const float r, const float h) noexcept {
    const float q = std::sqrt(p.x * p.x + p.z * p.z);
    const float k = r / std::max(h, 1.0e-4F);
    const float d1 = q - r * (0.5F - p.y / h);
    const float d2 = std::fabs(p.y) - h * 0.5F;
    return std::max(d1, d2);
}

[[nodiscard]] float SdPrism(const Vector3& p, const int n, const float r, const float h) noexcept {
    const float ang = static_cast<float>(Pi) / static_cast<float>(std::max(3, n));
    float a = std::atan2(p.z, p.x);
    a = std::fmod(a + Pi, 2.0F * ang) - ang;
    const float radial = std::sqrt(p.x * p.x + p.z * p.z) * std::cos(a) - r * std::cos(ang);
    const float dY = std::fabs(p.y) - h * 0.5F;
    return std::max(radial, dY);
}

// Marching cubes edge table (12 bits) and triangle table truncated via classic lookup.
constexpr int kEdgeTable[256] = {
        0x0,    0x109,  0x203,  0x30a,  0x406,  0x50f,  0x605,  0x70c,  0x80c,  0x905,  0xa0f,  0xb06,  0xc0a,
        0xd03,  0xe09,  0xf00,  0x190,  0x99,   0x393,  0x29a,  0x596,  0x49f,  0x795,  0x69c,  0x99c,  0x895,
        0xb9f,  0xa96,  0xd9a,  0xc93,  0xf99,  0xe90,  0x230,  0x339,  0x33,   0x13a,  0x636,  0x73f,  0x435,
        0x53c,  0xa3c,  0xb35,  0x83f,  0x936,  0xe3a,  0xf33,  0xc39,  0xd30,  0x3a0,  0x2a9,  0x1a3,  0xaa,
        0x7a6,  0x6af,  0x5a5,  0x4ac,  0xbac,  0xaa5,  0x9af,  0x8a6,  0xfaa,  0xea3,  0xda9,  0xca0,  0x460,
        0x569,  0x663,  0x76a,  0x66,   0x16f,  0x265,  0x36c,  0xc6c,  0xd65,  0xe6f,  0xf66,  0x86a,  0x963,
        0xa69,  0xb60,  0x5f0,  0x4f9,  0x7f3,  0x6fa,  0x1f6,  0xff,   0x3f5,  0x2fc,  0xdfc,  0xcf5,  0xfff,
        0xef6,  0x9fa,  0x8f3,  0xbf9,  0xaf0,  0x650,  0x759,  0x453,  0x55a,  0x256,  0x35f,  0x55,   0x15c,
        0xe5c,  0xf55,  0xc5f,  0xd56,  0xa5a,  0xb53,  0x859,  0x950,  0x7c0,  0x6c9,  0x5c3,  0x4ca,  0x3c6,
        0x2cf,  0x1c5,  0xcc,   0xfcc,  0xec5,  0xdcf,  0xcc6,  0xbca,  0xac3,  0x9c9,  0x8c0,  0x8c0,  0x9c9,
        0xac3,  0xbca,  0xcc6,  0xdcf,  0xec5,  0xfcc,  0xcc,   0x1c5,  0x2cf,  0x3c6,  0x4ca,  0x5c3,  0x6c9,
        0x7c0,  0x950,  0x859,  0xb53,  0xa5a,  0xd56,  0xc5f,  0xf55,  0xe5c,  0x15c,  0x55,   0x35f,  0x256,
        0x55a,  0x453,  0x759,  0x650,  0xaf0,  0xbf9,  0x8f3,  0x9fa,  0xef6,  0xfff,  0xcf5,  0xdfc,  0x2fc,
        0x3f5,  0xff,   0x1f6,  0x6fa,  0x7f3,  0x4f9,  0x5f0,  0xb60,  0xa69,  0x963,  0x86a,  0xf66,  0xe6f,
        0xd65,  0xc6c,  0x36c,  0x265,  0x16f,  0x66,   0x76a,  0x663,  0x569,  0x460,  0xca0,  0xda9,  0xea3,
        0xfaa,  0x8a6,  0x9af,  0xaa5,  0xbac,  0x4ac,  0x5a5,  0x6af,  0x7a6,  0xaa,   0x1a3,  0x2a9,  0x3a0,
        0xd30,  0xc39,  0xf33,  0xe3a,  0x936,  0x83f,  0xb35,  0xa3c,  0x53c,  0x435,  0x73f,  0x636,  0x13a,
        0x33,   0x339,  0x230,  0xe90,  0xf99,  0xc93,  0xd9a,  0xa96,  0xb9f,  0x895,  0x99c,  0x69c,  0x795,
        0x49f,  0x596,  0x29a,  0x393,  0x99,   0x190,  0xf00,  0xe09,  0xd03,  0xc0a,  0xb06,  0xa0f,  0x905,
        0x80c,  0x70c,  0x605,  0x50f,  0x406,  0x30a,  0x203,  0x109,  0x0};

// Compact triangle table: each cube case lists edge indices ending with -1.
// Full 256*16 table — generated subset: for v1 use tetrahedral / naive surface from gradient when edge empty.
// We'll use a simplified dual approach: emit quads for sign-changing faces (surface nets lite).

void ExpandBounds(const ForgeSdfNode& node, Vector3& bmin, Vector3& bmax) {
    auto expandPoint = [&](const Vector3& p) {
        bmin.x = std::min(bmin.x, p.x);
        bmin.y = std::min(bmin.y, p.y);
        bmin.z = std::min(bmin.z, p.z);
        bmax.x = std::max(bmax.x, p.x);
        bmax.y = std::max(bmax.y, p.y);
        bmax.z = std::max(bmax.z, p.z);
    };

    switch (node.op) {
        case ForgeSdfOp::Box: {
            const Vector3 h = node.size * 0.5F;
            for (int i = 0; i < 8; ++i) {
                Vector3 c{(i & 1) ? h.x : -h.x, (i & 2) ? h.y : -h.y, (i & 4) ? h.z : -h.z};
                expandPoint(TransformPoint(node.localToWorld, c));
            }
            break;
        }
        case ForgeSdfOp::Sphere: {
            for (int i = 0; i < 8; ++i) {
                Vector3 c{(i & 1) ? node.radius : -node.radius,
                          (i & 2) ? node.radius : -node.radius,
                          (i & 4) ? node.radius : -node.radius};
                expandPoint(TransformPoint(node.localToWorld, c));
            }
            break;
        }
        case ForgeSdfOp::Cylinder:
        case ForgeSdfOp::Capsule:
        case ForgeSdfOp::Cone:
        case ForgeSdfOp::Prism: {
            const float r = node.radius;
            const float h = node.height * 0.5F;
            for (int i = 0; i < 8; ++i) {
                Vector3 c{(i & 1) ? r : -r, (i & 2) ? h : -h, (i & 4) ? r : -r};
                expandPoint(TransformPoint(node.localToWorld, c));
            }
            break;
        }
        case ForgeSdfOp::Union:
        case ForgeSdfOp::Difference:
        case ForgeSdfOp::Intersection:
            if (node.a) {
                ExpandBounds(*node.a, bmin, bmax);
            }
            if (node.b) {
                ExpandBounds(*node.b, bmin, bmax);
            }
            break;
        case ForgeSdfOp::Transform:
            if (node.a) {
                ExpandBounds(*node.a, bmin, bmax);
            }
            break;
    }
}

[[nodiscard]] Vector3 LerpEdge(const Vector3& a, const Vector3& b, const float va, const float vb) noexcept {
    const float d = vb - va;
    const float t = (std::fabs(d) < 1.0e-8F) ? 0.5F : (-va / d);
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

}  // namespace

float EvalForgeSdf(const ForgeSdfNode& node, const Vector3& p) noexcept {
    switch (node.op) {
        case ForgeSdfOp::Transform: {
            Matrix4 inv{};
            if (!node.localToWorld.TryInvert(inv)) {
                inv = Matrix4::Identity;
            }
            return node.a ? EvalForgeSdf(*node.a, TransformPoint(inv, p)) : 1.0e6F;
        }
        case ForgeSdfOp::Box: {
            Matrix4 inv{};
            if (!node.localToWorld.TryInvert(inv)) {
                inv = Matrix4::Identity;
            }
            return SdBox(TransformPoint(inv, p), node.size);
        }
        case ForgeSdfOp::Cylinder: {
            Matrix4 inv{};
            if (!node.localToWorld.TryInvert(inv)) {
                inv = Matrix4::Identity;
            }
            return SdCylinder(TransformPoint(inv, p), node.radius, node.height);
        }
        case ForgeSdfOp::Sphere: {
            Matrix4 inv{};
            if (!node.localToWorld.TryInvert(inv)) {
                inv = Matrix4::Identity;
            }
            return SdSphere(TransformPoint(inv, p), node.radius);
        }
        case ForgeSdfOp::Capsule: {
            Matrix4 inv{};
            if (!node.localToWorld.TryInvert(inv)) {
                inv = Matrix4::Identity;
            }
            return SdCapsule(TransformPoint(inv, p), node.radius, node.height);
        }
        case ForgeSdfOp::Cone: {
            Matrix4 inv{};
            if (!node.localToWorld.TryInvert(inv)) {
                inv = Matrix4::Identity;
            }
            return SdCone(TransformPoint(inv, p), node.radius, node.height);
        }
        case ForgeSdfOp::Prism: {
            Matrix4 inv{};
            if (!node.localToWorld.TryInvert(inv)) {
                inv = Matrix4::Identity;
            }
            return SdPrism(TransformPoint(inv, p), node.sides, node.radius, node.height);
        }
        case ForgeSdfOp::Union:
            return std::min(
                    node.a ? EvalForgeSdf(*node.a, p) : 1.0e6F, node.b ? EvalForgeSdf(*node.b, p) : 1.0e6F);
        case ForgeSdfOp::Difference: {
            const float da = node.a ? EvalForgeSdf(*node.a, p) : 1.0e6F;
            const float db = node.b ? EvalForgeSdf(*node.b, p) : 1.0e6F;
            return std::max(da, -db);
        }
        case ForgeSdfOp::Intersection:
            return std::max(
                    node.a ? EvalForgeSdf(*node.a, p) : 1.0e6F, node.b ? EvalForgeSdf(*node.b, p) : 1.0e6F);
    }
    return 1.0e6F;
}

SharedPtr<ForgeSdfNode> MakeSdfBox(const float sx, const float sy, const float sz) {
    auto n = MakeShared<ForgeSdfNode>();
    n->op = ForgeSdfOp::Box;
    n->size = {sx, sy, sz};
    return n;
}

SharedPtr<ForgeSdfNode> MakeSdfCylinder(const float r, const float h) {
    auto n = MakeShared<ForgeSdfNode>();
    n->op = ForgeSdfOp::Cylinder;
    n->radius = r;
    n->height = h;
    return n;
}

SharedPtr<ForgeSdfNode> MakeSdfSphere(const float r) {
    auto n = MakeShared<ForgeSdfNode>();
    n->op = ForgeSdfOp::Sphere;
    n->radius = r;
    return n;
}

SharedPtr<ForgeSdfNode> MakeSdfCapsule(const float r, const float h) {
    auto n = MakeShared<ForgeSdfNode>();
    n->op = ForgeSdfOp::Capsule;
    n->radius = r;
    n->height = h;
    return n;
}

SharedPtr<ForgeSdfNode> MakeSdfCone(const float r, const float h) {
    auto n = MakeShared<ForgeSdfNode>();
    n->op = ForgeSdfOp::Cone;
    n->radius = r;
    n->height = h;
    return n;
}

SharedPtr<ForgeSdfNode> MakeSdfPrism(const int nSides, const float r, const float h) {
    auto n = MakeShared<ForgeSdfNode>();
    n->op = ForgeSdfOp::Prism;
    n->sides = std::max(3, nSides);
    n->radius = r;
    n->height = h;
    return n;
}

SharedPtr<ForgeSdfNode> MakeSdfBinary(const ForgeSdfOp op, SharedPtr<ForgeSdfNode> a, SharedPtr<ForgeSdfNode> b) {
    auto n = MakeShared<ForgeSdfNode>();
    n->op = op;
    n->a = MoveTemp(a);
    n->b = MoveTemp(b);
    return n;
}

SharedPtr<ForgeSdfNode> MakeSdfTransformed(SharedPtr<ForgeSdfNode> child, const Matrix4& xform) {
    if (!child) {
        return {};
    }
    // Copy-on-write leaf bake when uniquely owned; otherwise wrap.
    if (child->op == ForgeSdfOp::Box || child->op == ForgeSdfOp::Cylinder || child->op == ForgeSdfOp::Sphere ||
        child->op == ForgeSdfOp::Capsule || child->op == ForgeSdfOp::Cone || child->op == ForgeSdfOp::Prism) {
        auto baked = MakeShared<ForgeSdfNode>(*child);
        baked->localToWorld = xform * baked->localToWorld;
        return baked;
    }
    auto n = MakeShared<ForgeSdfNode>();
    n->op = ForgeSdfOp::Transform;
    n->localToWorld = xform;
    n->a = MoveTemp(child);
    return n;
}

Mesh MeshFromForgeSdf(const ForgeSdfNode& root, const float cellSize, const int padCells) noexcept {
    Vector3 bmin{1.0e6F, 1.0e6F, 1.0e6F};
    Vector3 bmax{-1.0e6F, -1.0e6F, -1.0e6F};
    ExpandBounds(root, bmin, bmax);
    const float pad = cellSize * static_cast<float>(std::max(1, padCells));
    bmin = {bmin.x - pad, bmin.y - pad, bmin.z - pad};
    bmax = {bmax.x + pad, bmax.y + pad, bmax.z + pad};

    const float cs = std::max(0.02F, cellSize);
    const int nx = std::clamp(static_cast<int>(std::ceil((bmax.x - bmin.x) / cs)), 4, 96);
    const int ny = std::clamp(static_cast<int>(std::ceil((bmax.y - bmin.y) / cs)), 4, 96);
    const int nz = std::clamp(static_cast<int>(std::ceil((bmax.z - bmin.z) / cs)), 4, 96);
    const float dx = (bmax.x - bmin.x) / static_cast<float>(nx);
    const float dy = (bmax.y - bmin.y) / static_cast<float>(ny);
    const float dz = (bmax.z - bmin.z) / static_cast<float>(nz);

    std::vector<float> grid(static_cast<std::size_t>((nx + 1) * (ny + 1) * (nz + 1)));
    auto idx = [nx, ny](int x, int y, int z) noexcept {
        return static_cast<std::size_t>(x + (nx + 1) * (y + (ny + 1) * z));
    };
    for (int z = 0; z <= nz; ++z) {
        for (int y = 0; y <= ny; ++y) {
            for (int x = 0; x <= nx; ++x) {
                const Vector3 p{
                        bmin.x + dx * static_cast<float>(x),
                        bmin.y + dy * static_cast<float>(y),
                        bmin.z + dz * static_cast<float>(z)};
                grid[idx(x, y, z)] = EvalForgeSdf(root, p);
            }
        }
    }

    Mesh mesh{Utf8String("forge_sdf")};
    // Surface nets / dual contour lite: for each cell with a sign change, place a vertex and connect faces.
    std::vector<int> cellVert(static_cast<std::size_t>(nx * ny * nz), -1);
    auto cellIndex = [nx, ny](int x, int y, int z) noexcept { return x + nx * (y + ny * z); };

    for (int z = 0; z < nz; ++z) {
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                const float v000 = grid[idx(x, y, z)];
                const float v100 = grid[idx(x + 1, y, z)];
                const float v010 = grid[idx(x, y + 1, z)];
                const float v110 = grid[idx(x + 1, y + 1, z)];
                const float v001 = grid[idx(x, y, z + 1)];
                const float v101 = grid[idx(x + 1, y, z + 1)];
                const float v011 = grid[idx(x, y + 1, z + 1)];
                const float v111 = grid[idx(x + 1, y + 1, z + 1)];
                const int mask = (v000 < 0 ? 1 : 0) | (v100 < 0 ? 2 : 0) | (v010 < 0 ? 4 : 0) | (v110 < 0 ? 8 : 0) |
                                 (v001 < 0 ? 16 : 0) | (v101 < 0 ? 32 : 0) | (v011 < 0 ? 64 : 0) |
                                 (v111 < 0 ? 128 : 0);
                if (mask == 0 || mask == 255) {
                    continue;
                }
                Vector3 sum{0, 0, 0};
                int count = 0;
                auto addEdge = [&](const Vector3& a, const Vector3& b, float va, float vb) {
                    if ((va < 0) != (vb < 0)) {
                        sum += LerpEdge(a, b, va, vb);
                        ++count;
                    }
                };
                const Vector3 p000{bmin.x + dx * x, bmin.y + dy * y, bmin.z + dz * z};
                const Vector3 p100{p000.x + dx, p000.y, p000.z};
                const Vector3 p010{p000.x, p000.y + dy, p000.z};
                const Vector3 p110{p000.x + dx, p000.y + dy, p000.z};
                const Vector3 p001{p000.x, p000.y, p000.z + dz};
                const Vector3 p101{p000.x + dx, p000.y, p000.z + dz};
                const Vector3 p011{p000.x, p000.y + dy, p000.z + dz};
                const Vector3 p111{p000.x + dx, p000.y + dy, p000.z + dz};
                addEdge(p000, p100, v000, v100);
                addEdge(p010, p110, v010, v110);
                addEdge(p001, p101, v001, v101);
                addEdge(p011, p111, v011, v111);
                addEdge(p000, p010, v000, v010);
                addEdge(p100, p110, v100, v110);
                addEdge(p001, p011, v001, v011);
                addEdge(p101, p111, v101, v111);
                addEdge(p000, p001, v000, v001);
                addEdge(p100, p101, v100, v101);
                addEdge(p010, p011, v010, v011);
                addEdge(p110, p111, v110, v111);
                if (count == 0) {
                    continue;
                }
                const Vector3 pos = sum * (1.0F / static_cast<float>(count));
                // Analytic normal via central differences.
                const float e = cs * 0.5F;
                Vector3 n{
                        EvalForgeSdf(root, {pos.x + e, pos.y, pos.z}) - EvalForgeSdf(root, {pos.x - e, pos.y, pos.z}),
                        EvalForgeSdf(root, {pos.x, pos.y + e, pos.z}) - EvalForgeSdf(root, {pos.x, pos.y - e, pos.z}),
                        EvalForgeSdf(root, {pos.x, pos.y, pos.z + e}) - EvalForgeSdf(root, {pos.x, pos.y, pos.z - e})};
                if (n.LengthSquared() > 1.0e-10F) {
                    n = n.Normalized();
                } else {
                    n = Vector3::UnitY;
                }
                Mesh::Vertex vert{};
                vert.position = pos;
                vert.normal = n;
                vert.texCoord = {
                        (pos.x - bmin.x) / std::max(bmax.x - bmin.x, 1.0e-4F),
                        (pos.z - bmin.z) / std::max(bmax.z - bmin.z, 1.0e-4F)};
                const auto vi = static_cast<int>(mesh.GetVertices().GetSize());
                mesh.AddVertex(vert);
                cellVert[static_cast<std::size_t>(cellIndex(x, y, z))] = vi;
                (void)kEdgeTable;  // reserved for full MC upgrade
            }
        }
    }

    auto emitQuad = [&](int a, int b, int c, int d, bool flip) {
        if (a < 0 || b < 0 || c < 0 || d < 0) {
            return;
        }
        if (!flip) {
            mesh.AddTriangle(static_cast<std::uint32_t>(a), static_cast<std::uint32_t>(b), static_cast<std::uint32_t>(c));
            mesh.AddTriangle(static_cast<std::uint32_t>(a), static_cast<std::uint32_t>(c), static_cast<std::uint32_t>(d));
        } else {
            mesh.AddTriangle(static_cast<std::uint32_t>(a), static_cast<std::uint32_t>(c), static_cast<std::uint32_t>(b));
            mesh.AddTriangle(static_cast<std::uint32_t>(a), static_cast<std::uint32_t>(d), static_cast<std::uint32_t>(c));
        }
    };

    for (int z = 0; z < nz; ++z) {
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                const int self = cellVert[static_cast<std::size_t>(cellIndex(x, y, z))];
                if (self < 0) {
                    continue;
                }
                if (x + 1 < nx) {
                    const float a = grid[idx(x + 1, y, z)];
                    const float b = grid[idx(x + 1, y + 1, z)];
                    const float c = grid[idx(x + 1, y + 1, z + 1)];
                    const float d = grid[idx(x + 1, y, z + 1)];
                    if ((a < 0) != (b < 0) || (b < 0) != (c < 0) || (c < 0) != (d < 0) || (d < 0) != (a < 0)) {
                        const int n = cellVert[static_cast<std::size_t>(cellIndex(x + 1, y, z))];
                        const int n2 = (y + 1 < ny) ? cellVert[static_cast<std::size_t>(cellIndex(x + 1, y + 1, z))] : -1;
                        const int n3 = (y + 1 < ny && z + 1 < nz)
                                               ? cellVert[static_cast<std::size_t>(cellIndex(x + 1, y + 1, z + 1))]
                                               : -1;
                        const int n4 = (z + 1 < nz) ? cellVert[static_cast<std::size_t>(cellIndex(x + 1, y, z + 1))] : -1;
                        emitQuad(self, n, n3 >= 0 ? n3 : n, n4 >= 0 ? n4 : self, a >= 0);
                        (void)n2;
                    }
                }
                if (y + 1 < ny) {
                    const float a = grid[idx(x, y + 1, z)];
                    const float b = grid[idx(x + 1, y + 1, z)];
                    const float c = grid[idx(x + 1, y + 1, z + 1)];
                    const float d = grid[idx(x, y + 1, z + 1)];
                    if ((a < 0) != (b < 0) || (b < 0) != (c < 0) || (c < 0) != (d < 0) || (d < 0) != (a < 0)) {
                        const int n = cellVert[static_cast<std::size_t>(cellIndex(x, y + 1, z))];
                        const int n3 = (x + 1 < nx && z + 1 < nz)
                                               ? cellVert[static_cast<std::size_t>(cellIndex(x + 1, y + 1, z + 1))]
                                               : -1;
                        const int n4 = (z + 1 < nz) ? cellVert[static_cast<std::size_t>(cellIndex(x, y + 1, z + 1))] : -1;
                        const int n2 = (x + 1 < nx) ? cellVert[static_cast<std::size_t>(cellIndex(x + 1, y + 1, z))] : -1;
                        emitQuad(self, n2, n3, n4, a >= 0);
                        (void)n;
                    }
                }
                if (z + 1 < nz) {
                    const float a = grid[idx(x, y, z + 1)];
                    const float b = grid[idx(x + 1, y, z + 1)];
                    const float c = grid[idx(x + 1, y + 1, z + 1)];
                    const float d = grid[idx(x, y + 1, z + 1)];
                    if ((a < 0) != (b < 0) || (b < 0) != (c < 0) || (c < 0) != (d < 0) || (d < 0) != (a < 0)) {
                        const int n2 = (x + 1 < nx) ? cellVert[static_cast<std::size_t>(cellIndex(x + 1, y, z + 1))] : -1;
                        const int n3 = (x + 1 < nx && y + 1 < ny)
                                               ? cellVert[static_cast<std::size_t>(cellIndex(x + 1, y + 1, z + 1))]
                                               : -1;
                        const int n4 = (y + 1 < ny) ? cellVert[static_cast<std::size_t>(cellIndex(x, y + 1, z + 1))] : -1;
                        emitQuad(self, n2, n3, n4, a >= 0);
                    }
                }
            }
        }
    }

    if (mesh.GetIndices().IsEmpty() && !mesh.GetVertices().IsEmpty()) {
        // Fallback: keep vertices; create a degenerate-safe empty mesh by adding a unit box instead.
        return Mesh::CreateUnitCube();
    }
    if (mesh.GetVertices().IsEmpty()) {
        return Mesh::CreateUnitCube();
    }

    MeshSubmesh sub{};
    sub.indexOffset = 0;
    sub.indexCount = static_cast<std::uint32_t>(mesh.GetIndices().GetSize());
    sub.materialIndex = 0;
    mesh.GetSubmeshes().PushBack(sub);
    return mesh;
}

namespace {

void TransformAnalyticalMeshInPlace(Mesh& mesh, const Matrix4& xform) {
    for (std::size_t i = 0; i < mesh.GetVertices().GetSize(); ++i) {
        auto& v = mesh.GetVertices()[i];
        const Vector4 wp = xform * Vector4(v.position.x, v.position.y, v.position.z, 1.0F);
        v.position = {wp.x, wp.y, wp.z};
        const Vector4 wn = xform * Vector4(v.normal.x, v.normal.y, v.normal.z, 0.0F);
        Vector3 nn{wn.x, wn.y, wn.z};
        v.normal = nn.LengthSquared() > 1.0e-10F ? nn.Normalized() : Vector3::UnitY;
    }
}

}  // namespace

Mesh MeshFromAnalyticalSdfLeaf(const ForgeSdfNode& n) {
    Mesh mesh{};
    switch (n.op) {
        case ForgeSdfOp::Box: {
            mesh = Mesh::CreateUnitCube();
            for (std::size_t i = 0; i < mesh.GetVertices().GetSize(); ++i) {
                auto& v = mesh.GetVertices()[i];
                v.position.x *= n.size.x * 0.5F;
                v.position.y *= n.size.y * 0.5F;
                v.position.z *= n.size.z * 0.5F;
            }
            break;
        }
        case ForgeSdfOp::Sphere:
            mesh = Mesh::CreateSkySphere(n.radius, 12, 20);
            break;
        case ForgeSdfOp::Cylinder:
            mesh = Mesh::CreateCylinder(n.radius, n.height, 20, true);
            break;
        case ForgeSdfOp::Capsule:
            mesh = Mesh::CreateCapsule(n.radius, n.height, 8, 20);
            break;
        case ForgeSdfOp::Cone:
            // Approximate cone with capped cylinder until a dedicated cone mesh exists.
            mesh = Mesh::CreateCylinder(n.radius, n.height, 20, true);
            break;
        case ForgeSdfOp::Prism:
            mesh = Mesh::CreateCylinder(n.radius, n.height, std::max(3, n.sides), true);
            break;
        default:
            return Mesh::CreateUnitCube();
    }
    TransformAnalyticalMeshInPlace(mesh, n.localToWorld);
    return mesh;
}

}  // namespace Spark
