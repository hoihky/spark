#include <gtest/gtest.h>

#include "afire/scene/water/WaterSurfaceMesh.hpp"

namespace {

TEST(WaterSurfaceMeshTest, SubdivisionsProduceExpectedTopology) {
    const std::size_t vertexCount = Afire::WaterSurfaceMesh::VertexCountForSubdivisions(4);
    const std::size_t indexCount = Afire::WaterSurfaceMesh::IndexCountForSubdivisions(4);
    EXPECT_EQ(vertexCount, 25U);
    EXPECT_EQ(indexCount, 96U);
}

TEST(WaterSurfaceMeshTest, RebuildWhenSnappedAnchorChanges) {
    Afire::WaterSurfaceMeshSettings settings{};
    settings.SetTileHalfExtent(50.0F);
    Afire::WaterSurfaceMesh surface(settings);

    surface.RebuildTile(50.0F, 50.0F, {0.0F, 0.0F});
    EXPECT_FALSE(surface.ShouldRebuildForCamera({10.0F, 0.0F, 10.0F}));
    EXPECT_TRUE(surface.ShouldRebuildForCamera({120.0F, 0.0F, 10.0F}));
}

TEST(WaterSurfaceMeshTest, SnapAnchorCentersOnWorldOrigin) {
    Afire::WaterSurfaceMeshSettings settings{};
    settings.SetTileHalfExtent(128.0F);
    Afire::WaterSurfaceMesh surface(settings);

    const Afire::Vector2 nearIsland = surface.ComputeSnappedAnchorXZ({58.0F, 0.0F, 22.0F});
    const Afire::Vector2 oppositeSide = surface.ComputeSnappedAnchorXZ({-42.0F, 0.0F, -18.0F});
    EXPECT_FLOAT_EQ(nearIsland.x, 0.0F);
    EXPECT_FLOAT_EQ(nearIsland.y, 0.0F);
    EXPECT_FLOAT_EQ(oppositeSide.x, 0.0F);
    EXPECT_FLOAT_EQ(oppositeSide.y, 0.0F);
}

TEST(WaterSurfaceMeshTest, SnapAnchorToTileGrid) {
    Afire::WaterSurfaceMeshSettings settings{};
    settings.SetTileHalfExtent(50.0F);
    Afire::WaterSurfaceMesh surface(settings);

    const Afire::Vector2 anchor = surface.ComputeSnappedAnchorXZ({123.0F, 0.0F, 77.0F});
    EXPECT_FLOAT_EQ(anchor.x, 100.0F);
    EXPECT_FLOAT_EQ(anchor.y, 100.0F);
}

TEST(WaterSurfaceMeshTest, RebuildBumpsGeometryRevision) {
    Afire::WaterSurfaceMesh surface({});
    const std::uint32_t revisionBefore = surface.GetMesh()->GetGeometryRevision();
    surface.RebuildTile(8.0F, 8.0F, {0.0F, 0.0F});
    EXPECT_GT(surface.GetMesh()->GetGeometryRevision(), revisionBefore);
}

}  // namespace
