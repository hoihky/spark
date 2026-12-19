#include <gtest/gtest.h>

#include "afire/math/Frustum.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/foliage/GrassChunkCoordinate.hpp"
#include "afire/scene/foliage/GrassChunkFrustumCull.hpp"
#include "afire/scene/foliage/GrassTerrainSurfaceProbe.hpp"

TEST(GrassChunkFrustumCullTest, ChunkBehindCameraFailsIntersection) {
    const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(1.0471975F, 16.0F / 9.0F, 0.1F, 500.0F);
    const Afire::Vector3 camera{0.0F, 2.0F, 8.0F};
    const Afire::Matrix4 view = Afire::Matrix4::LookAt(camera, Afire::Vector3::Zero, {0.0F, 1.0F, 0.0F});
    const Afire::Frustum frustum = Afire::Frustum::FromColumnMajorViewProjection(proj * view);

    const Afire::GrassChunkCoordinate nearChunk =
            Afire::GrassChunkCoordinate::FromWorldPosition(0.0F, 0.0F, 32.0F);
    const Afire::GrassChunkCoordinate farChunk =
            Afire::GrassChunkCoordinate::FromWorldPosition(160.0F, 0.0F, 32.0F);

    Afire::GrassTerrainSurfaceProbe probe{};
    const Afire::Vector3 fallback = Afire::Vector3::Zero;
    constexpr float kChunkSize = 32.0F;

    EXPECT_TRUE(Afire::GrassChunkFrustumCull::IntersectsChunk(
            nearChunk, kChunkSize, frustum, probe, 0.68F, fallback));
    EXPECT_FALSE(Afire::GrassChunkFrustumCull::IntersectsChunk(
            farChunk, kChunkSize, frustum, probe, 0.68F, fallback));
}