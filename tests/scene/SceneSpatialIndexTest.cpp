#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <vector>

#include "afire/math/Frustum.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/spatial/BvhTree.hpp"
#include "afire/scene/spatial/OctTree.hpp"
#include "afire/scene/spatial/QuadTree.hpp"
#include "afire/scene/spatial/SpatialBoundsUtil.hpp"

namespace {

[[nodiscard]] Afire::Frustum MakeTestFrustum() {
    const Afire::Matrix4 proj = Afire::Matrix4::PerspectiveVulkan(1.0471975F, 16.0F / 9.0F, 0.1F, 500.0F);
    const Afire::Matrix4 view =
            Afire::Matrix4::LookAt({0.0F, 2.0F, 8.0F}, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    return Afire::Frustum::FromColumnMajorViewProjection(proj * view);
}

[[nodiscard]] Afire::AxisAlignedBox BoxAt(const float x, const float z, const float half = 0.5F) {
    return Afire::AxisAlignedBox::FromMinMax(
            {x - half, -half, z - half},
            {x + half, half, z + half});
}

void CollectBruteForce(
        const Afire::Frustum& frustum,
        const Afire::AxisAlignedBox* bounds,
        const std::size_t count,
        std::vector<int>& out) {
    out.clear();
    for (std::size_t i = 0; i < count; ++i) {
        if (frustum.Intersects(bounds[i])) {
            out.push_back(static_cast<int>(i));
        }
    }
    std::sort(out.begin(), out.end());
}

template<typename TreeFn>
void ExpectMatchesBruteForce(
        const Afire::Frustum& frustum,
        const std::array<Afire::AxisAlignedBox, 9>& bounds,
        TreeFn&& runTreeQuery) {
    std::vector<int> expected;
    CollectBruteForce(frustum, bounds.data(), bounds.size(), expected);

    std::vector<int> actual;
    runTreeQuery([&](const int index) { actual.push_back(index); });
    std::sort(actual.begin(), actual.end());

    EXPECT_EQ(actual, expected);
}

}  // namespace

TEST(SceneSpatialIndexTest, BvhFrustumQueryMatchesBruteForce) {
    const Afire::Frustum frustum = MakeTestFrustum();
    const std::array<Afire::AxisAlignedBox, 9> bounds = {
            BoxAt(-12.0F, -12.0F),
            BoxAt(0.0F, -12.0F),
            BoxAt(12.0F, -12.0F),
            BoxAt(-12.0F, 0.0F),
            BoxAt(0.0F, 0.0F),
            BoxAt(12.0F, 0.0F),
            BoxAt(-12.0F, 12.0F),
            BoxAt(0.0F, 12.0F),
            BoxAt(12.0F, 12.0F),
    };

    Afire::BvhTree tree;
    tree.Build(bounds.data(), bounds.size());

    ExpectMatchesBruteForce(frustum, bounds, [&](auto&& onItem) {
        tree.QueryFrustum(frustum, bounds.data(), onItem);
    });
    EXPECT_EQ(tree.ItemCount(), bounds.size());
}

TEST(SceneSpatialIndexTest, BvhBuildIfChangedSkipsIdenticalFingerprint) {
    const std::array<Afire::AxisAlignedBox, 3> bounds = {
            BoxAt(0.0F, 0.0F),
            BoxAt(4.0F, 0.0F),
            BoxAt(8.0F, 0.0F),
    };
    const std::uint64_t fp = Afire::SpatialBoundsUtil::FingerprintAxisAlignedBoxes(bounds.data(), bounds.size());

    Afire::BvhTree tree;
    tree.BuildIfChanged(bounds.data(), bounds.size(), fp);
    EXPECT_FALSE(tree.IsEmpty());
    const std::size_t nodeCountAfterFirst = tree.ItemCount();

    tree.BuildIfChanged(bounds.data(), bounds.size(), fp);
    EXPECT_EQ(tree.ItemCount(), nodeCountAfterFirst);
}

TEST(SceneSpatialIndexTest, OctTreeFrustumQueryMatchesBruteForce) {
    const Afire::Frustum frustum = MakeTestFrustum();
    const std::array<Afire::AxisAlignedBox, 9> bounds = {
            BoxAt(-12.0F, -12.0F),
            BoxAt(0.0F, -12.0F),
            BoxAt(12.0F, -12.0F),
            BoxAt(-12.0F, 0.0F),
            BoxAt(0.0F, 0.0F),
            BoxAt(12.0F, 0.0F),
            BoxAt(-12.0F, 12.0F),
            BoxAt(0.0F, 12.0F),
            BoxAt(12.0F, 12.0F),
    };

    Afire::OctTree tree;
    tree.Reset(Afire::SpatialBoundsUtil::UnionSceneItemsPadded(bounds.data(), bounds.size()));
    for (int i = 0; i < static_cast<int>(bounds.size()); ++i) {
        tree.Insert(i, bounds.data(), bounds.size());
    }

    ExpectMatchesBruteForce(frustum, bounds, [&](auto&& onItem) {
        tree.QueryFrustum(frustum, bounds.data(), onItem);
    });
}

TEST(SceneSpatialIndexTest, QuadTreeFrustumQueryMatchesBruteForce) {
    const Afire::Frustum frustum = MakeTestFrustum();
    const std::array<Afire::AxisAlignedBox, 9> bounds = {
            BoxAt(-12.0F, -12.0F),
            BoxAt(0.0F, -12.0F),
            BoxAt(12.0F, -12.0F),
            BoxAt(-12.0F, 0.0F),
            BoxAt(0.0F, 0.0F),
            BoxAt(12.0F, 0.0F),
            BoxAt(-12.0F, 12.0F),
            BoxAt(0.0F, 12.0F),
            BoxAt(12.0F, 12.0F),
    };

    Afire::QuadTree tree;
    tree.Reset(-20.0F, 20.0F, -20.0F, 20.0F);
    for (int i = 0; i < static_cast<int>(bounds.size()); ++i) {
        tree.Insert(i, bounds.data(), bounds.size());
    }

    ExpectMatchesBruteForce(frustum, bounds, [&](auto&& onItem) {
        tree.QueryFrustum(frustum, bounds.data(), onItem);
    });
}