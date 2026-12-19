#include <gtest/gtest.h>

#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/foliage/FoliageInstanceRecord.hpp"
#include "afire/scene/foliage/GrassFieldInstanceDistanceSort.hpp"

TEST(GrassFieldInstanceDistanceSortTest, NearestSetChangesWhenViewMovesForward) {
    Afire::Array<Afire::FoliageInstanceRecord> source{};
    Afire::Array<Afire::FoliageInstanceRecord> destA{};
    Afire::Array<Afire::FoliageInstanceRecord> destB{};
    Afire::Array<bool> pickScratch{};

    for (int z = 0; z < 5; ++z) {
        Afire::FoliageInstanceRecord record{};
        record.SetModelMatrix(Afire::Matrix4::Translation({0.0F, 0.0F, static_cast<float>(z) * 4.0F}));
        source.PushBack(record);
    }

    const float maxViewSq = 400.0F * 400.0F;
    const Afire::Vector3 viewNear{0.0F, 0.0F, 0.0F};
    const Afire::Vector3 viewFar{0.0F, 0.0F, 14.0F};

    const std::size_t countA = Afire::GrassFieldInstanceDistanceSort::AppendNearestWithinView(
            source, viewNear, maxViewSq, 1U, destA, pickScratch);
    const std::size_t countB = Afire::GrassFieldInstanceDistanceSort::AppendNearestWithinView(
            source, viewFar, maxViewSq, 1U, destB, pickScratch);

    ASSERT_EQ(countA, 1U);
    ASSERT_EQ(countB, 1U);
    ASSERT_NEAR(destA[0].GetModelMatrix().m[14], 0.0F, 0.001F);
    ASSERT_NEAR(destB[0].GetModelMatrix().m[14], 12.0F, 0.001F);
}