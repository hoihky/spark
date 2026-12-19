#include <gtest/gtest.h>

#include "afire/physics/2d/colliders/DynamicCollider2D.hpp"
#include "afire/physics/3d/colliders/DynamicCollider3D.hpp"

TEST(DynamicColliderTest, Collider2DLegacyRoundTripPreservesBounds) {
    Afire::DynamicCollider2DSim legacy{};
    legacy.shape = Afire::DynamicCollider2DShape::Circle;
    legacy.circleCx = 1.0F;
    legacy.circleCy = 2.0F;
    legacy.circleR = 0.75F;
    legacy.aabb = {0.25F, 1.25F, 1.75F, 2.75F};

    const Afire::DynamicCollider2D collider = Afire::DynamicCollider2D::FromLegacySnapshot(legacy);
    EXPECT_TRUE(collider.IsValid());
    EXPECT_TRUE(collider.OverlapsCircle(1.0F, 2.0F, 0.5F));

    const Afire::DynamicCollider2DSim roundTrip = collider.ToLegacySnapshot();
    EXPECT_EQ(roundTrip.shape, Afire::DynamicCollider2DShape::Circle);
    EXPECT_FLOAT_EQ(roundTrip.circleR, legacy.circleR);
}

TEST(DynamicColliderTest, Collider3DLegacyRoundTripPreservesTrackingPoint) {
    Afire::DynamicCollider3DSim legacy{};
    legacy.shape = Afire::DynamicCollider3DShape::Sphere;
    legacy.sphereCenter = {1.0F, 2.0F, 3.0F};
    legacy.sphereRadius = 0.5F;
    legacy.bounds = {0.5F, 1.5F, 2.5F, 1.5F, 2.5F, 3.5F};

    Afire::DynamicCollider3D collider = Afire::DynamicCollider3D::FromLegacySnapshot(legacy);
    EXPECT_TRUE(collider.IsValid());
    const Afire::Vector3 tracking = collider.GetTrackingPoint();
    EXPECT_FLOAT_EQ(tracking.x, legacy.sphereCenter.x);
    EXPECT_FLOAT_EQ(tracking.y, legacy.sphereCenter.y);
    EXPECT_FLOAT_EQ(tracking.z, legacy.sphereCenter.z);

    collider.Translate({1.0F, 0.0F, 0.0F});
    const Afire::Vector3 movedTracking = collider.GetTrackingPoint();
    EXPECT_FLOAT_EQ(movedTracking.x, tracking.x + 1.0F);
}

TEST(DynamicColliderTest, DynamicCollider2DOverlapsBoxBox) {
    Afire::DynamicCollider2DSim legacyA{};
    legacyA.shape = Afire::DynamicCollider2DShape::Box;
    legacyA.aabb = {0.0F, 0.0F, 2.0F, 2.0F};
    Afire::DynamicCollider2DSim legacyB{};
    legacyB.shape = Afire::DynamicCollider2DShape::Box;
    legacyB.aabb = {1.0F, 1.0F, 3.0F, 3.0F};

    const Afire::DynamicCollider2D a = Afire::DynamicCollider2D::FromLegacySnapshot(legacyA);
    const Afire::DynamicCollider2D b = Afire::DynamicCollider2D::FromLegacySnapshot(legacyB);
    EXPECT_TRUE(a.Overlaps(b));
}
