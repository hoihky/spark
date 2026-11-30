#include <gtest/gtest.h>

#include "spark/math/Frustum.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/foliage/GrassChunkCoordinate.hpp"
#include "spark/scene/foliage/GrassChunkFrustumCull.hpp"
#include "spark/scene/foliage/GrassTerrainSurfaceProbe.hpp"

TEST(GrassChunkFrustumCullTest, ChunkBehindCameraFailsIntersection) {
    const Spark::Matrix4 proj = Spark::Matrix4::PerspectiveVulkan(1.0471975F, 16.0F / 9.0F, 0.1F, 500.0F);
    const Spark::Vector3 camera{0.0F, 2.0F, 8.0F};
    const Spark::Matrix4 view = Spark::Matrix4::LookAt(camera, Spark::Vector3::Zero, {0.0F, 1.0F, 0.0F});
    const Spark::Frustum frustum = Spark::Frustum::FromColumnMajorViewProjection(proj * view);

    const Spark::GrassChunkCoordinate nearChunk =
            Spark::GrassChunkCoordinate::FromWorldPosition(0.0F, 0.0F, 32.0F);
    const Spark::GrassChunkCoordinate farChunk =
            Spark::GrassChunkCoordinate::FromWorldPosition(160.0F, 0.0F, 32.0F);

    Spark::GrassTerrainSurfaceProbe probe{};
    const Spark::Vector3 fallback = Spark::Vector3::Zero;
    constexpr float kChunkSize = 32.0F;

    EXPECT_TRUE(Spark::GrassChunkFrustumCull::IntersectsChunk(
            nearChunk, kChunkSize, frustum, probe, 0.68F, fallback));
    EXPECT_FALSE(Spark::GrassChunkFrustumCull::IntersectsChunk(
            farChunk, kChunkSize, frustum, probe, 0.68F, fallback));
}