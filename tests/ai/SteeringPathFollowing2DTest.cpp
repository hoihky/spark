#include "afire/ai/steering/SteeringBehaviors2D.hpp"

#include <gtest/gtest.h>

TEST(SteeringPathFollowing2DTest, AcceleratesTowardWaypoint) {
    Afire::Array<Afire::Vector2> path{};
    path.PushBack({10.0F, 0.0F});
    Afire::SteeringEnvironment2D env{};
    env.pathPoints = &path;
    env.maxSteeringSpeed = 4.0F;
    env.maxAcceleration = 8.0F;

    Afire::SteeringPathFollowing2D follow(1.0F);
    const Afire::Vector2 acc = follow.ComputeAcceleration({0.0F, 0.0F}, {0.0F, 0.0F}, env);
    EXPECT_GT(acc.x, 0.0F);
}
