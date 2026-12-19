#include "afire/forge/ForgeUv.hpp"

#include "afire/math/Constants.hpp"
#include "afire/math/Vector3.hpp"

#include <algorithm>
#include <cmath>

namespace Afire {
namespace {

void ComputeBounds(const Mesh& mesh, Vector3& bmin, Vector3& bmax) noexcept {
    bmin = {1.0e9F, 1.0e9F, 1.0e9F};
    bmax = {-1.0e9F, -1.0e9F, -1.0e9F};
    const auto& verts = mesh.GetVertices();
    if (verts.IsEmpty()) {
        bmin = {};
        bmax = {};
        return;
    }
    bmin = verts[0].position;
    bmax = verts[0].position;
    for (std::size_t i = 1; i < verts.GetSize(); ++i) {
        const Vector3& p = verts[i].position;
        bmin.x = std::min(bmin.x, p.x);
        bmin.y = std::min(bmin.y, p.y);
        bmin.z = std::min(bmin.z, p.z);
        bmax.x = std::max(bmax.x, p.x);
        bmax.y = std::max(bmax.y, p.y);
        bmax.z = std::max(bmax.z, p.z);
    }
}

}  // namespace

void ApplyForgeUvProjection(Mesh& mesh, const ForgeUvMode mode) noexcept {
    if (mode == ForgeUvMode::None || mesh.GetVertices().IsEmpty()) {
        return;
    }
    Vector3 bmin{};
    Vector3 bmax{};
    ComputeBounds(mesh, bmin, bmax);
    const Vector3 extent{
            std::max(1.0e-4F, bmax.x - bmin.x),
            std::max(1.0e-4F, bmax.y - bmin.y),
            std::max(1.0e-4F, bmax.z - bmin.z),
    };
    const Vector3 center{
            (bmin.x + bmax.x) * 0.5F,
            (bmin.y + bmax.y) * 0.5F,
            (bmin.z + bmax.z) * 0.5F,
    };

    for (std::size_t i = 0; i < mesh.GetVertices().GetSize(); ++i) {
        auto& v = mesh.GetVertices()[i];
        const Vector3& p = v.position;
        switch (mode) {
            case ForgeUvMode::Box: {
                // Dominant-axis planar unwrap into 0..1 using AABB.
                const Vector3 n = v.normal.LengthSquared() > 1.0e-10F ? v.normal.Normalized() : Vector3::UnitY;
                const float ax = std::fabs(n.x);
                const float ay = std::fabs(n.y);
                const float az = std::fabs(n.z);
                if (ax >= ay && ax >= az) {
                    v.texCoord = {(p.z - bmin.z) / extent.z, (p.y - bmin.y) / extent.y};
                } else if (ay >= ax && ay >= az) {
                    v.texCoord = {(p.x - bmin.x) / extent.x, (p.z - bmin.z) / extent.z};
                } else {
                    v.texCoord = {(p.x - bmin.x) / extent.x, (p.y - bmin.y) / extent.y};
                }
                break;
            }
            case ForgeUvMode::Cyl: {
                const float dx = p.x - center.x;
                const float dz = p.z - center.z;
                float u = std::atan2(dz, dx) / TwoPi;
                if (u < 0.0F) {
                    u += 1.0F;
                }
                const float vv = (p.y - bmin.y) / extent.y;
                v.texCoord = {u, vv};
                break;
            }
            case ForgeUvMode::Sphere: {
                const Vector3 d = (p - center);
                const float len = d.Length();
                const Vector3 n = len > 1.0e-8F ? d * (1.0F / len) : Vector3::UnitY;
                float u = std::atan2(n.z, n.x) / TwoPi;
                if (u < 0.0F) {
                    u += 1.0F;
                }
                const float vv = 0.5F - std::asin(std::clamp(n.y, -1.0F, 1.0F)) * InvPi;
                v.texCoord = {u, vv};
                break;
            }
            case ForgeUvMode::None:
            default:
                break;
        }
    }
}

}  // namespace Afire
