#include <gtest/gtest.h>

#include "afire/animation/AnimationJointMask.hpp"
#include "afire/animation/Skeleton.hpp"

TEST(AnimationJointMaskTest, MissingSpineJointReturnsFalse) {
    Afire::Skeleton skeleton{};
    Afire::AnimationJointMask mask{};
    EXPECT_FALSE(mask.TryBuildUpperBodyFromSpineName(skeleton, "spine"));
}
