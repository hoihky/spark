#include <gtest/gtest.h>

#include "afire/core/UniquePtr.hpp"
#include "afire/physics/2d/Collision2D.hpp"
#include "afire/physics/3d/Collision3D.hpp"
#include "afire/physics/2d/shapes/Shapes.hpp"
#include "afire/physics/3d/shapes/Shapes.hpp"

using namespace Afire;

namespace {

CollisionAabb2 MakeBox2D(const float minX, const float minY, const float maxX, const float maxY) {
    CollisionAabb2 box{};
    box.minX = minX;
    box.minY = minY;
    box.maxX = maxX;
    box.maxY = maxY;
    return box;
}

CollisionAabb3 MakeBox3D(
        const float minX,
        const float minY,
        const float minZ,
        const float maxX,
        const float maxY,
        const float maxZ) {
    CollisionAabb3 box{};
    box.minX = minX;
    box.minY = minY;
    box.minZ = minZ;
    box.maxX = maxX;
    box.maxY = maxY;
    box.maxZ = maxZ;
    return box;
}

}  // namespace

TEST(ShapeNarrowPhase2D, FactoryFromStaticColliderMatchesLegacyOverlap) {
    Afire::StaticCollider2D boxStatic{};
    boxStatic.shape = Afire::StaticCollider2DShape::Box;
    boxStatic.aabb = MakeBox2D(0.0F, 0.0F, 2.0F, 2.0F);

    Afire::StaticCollider2D circleStatic{};
    circleStatic.shape = Afire::StaticCollider2DShape::Circle;
    circleStatic.circleCx = 1.0F;
    circleStatic.circleCy = 1.0F;
    circleStatic.circleR = 0.5F;

    const Afire::UniquePtr<Afire::IShape2D> boxShape = Afire::ShapeFactory2D::CreateFromStaticCollider(boxStatic);
    const Afire::UniquePtr<Afire::IShape2D> circleShape = Afire::ShapeFactory2D::CreateFromStaticCollider(circleStatic);
    ASSERT_TRUE(boxShape);
    ASSERT_TRUE(circleShape);

    const CollisionAabb2 query = MakeBox2D(0.5F, 0.5F, 1.5F, 1.5F);
    EXPECT_EQ(boxShape->OverlapsAabb(query), Afire::StaticCollider2DOverlapsWorldAabb(boxStatic, query));
    EXPECT_EQ(circleShape->OverlapsAabb(query), Afire::StaticCollider2DOverlapsWorldAabb(circleStatic, query));
    EXPECT_EQ(
            Afire::NarrowPhase2D::Overlap(*boxShape, *circleShape),
            Afire::StaticCollider2DOverlapsWorldCircle(boxStatic, circleStatic.circleCx, circleStatic.circleCy, circleStatic.circleR));
}

TEST(ShapeNarrowPhase2D, CircleCircleContact) {
    const Afire::UniquePtr<Afire::IShape2D> a = Afire::ShapeFactory2D::CreateCircle(0.0F, 0.0F, 1.0F);
    const Afire::UniquePtr<Afire::IShape2D> b = Afire::ShapeFactory2D::CreateCircle(1.5F, 0.0F, 1.0F);
    ASSERT_TRUE(a);
    ASSERT_TRUE(b);

    Afire::ContactManifold2D manifold{};
    EXPECT_TRUE(Afire::NarrowPhase2D::ComputeContact(*a, *b, manifold));
    EXPECT_TRUE(manifold.HasContact());
    EXPECT_GT(manifold.penetration, 0.0F);
}

TEST(ShapeNarrowPhase3D, FactorySphereBoxOverlapMatchesLegacy) {
    Afire::StaticCollider3DSim boxStatic{};
    boxStatic.shape = Afire::StaticCollider3DShape::Box;
    boxStatic.aabb = MakeBox3D(0.0F, 0.0F, 0.0F, 2.0F, 2.0F, 2.0F);

    const Afire::Vector3 center{1.0F, 1.0F, 1.0F};
    const float radius = 0.75F;

    const Afire::UniquePtr<Afire::IShape3D> boxShape = Afire::ShapeFactory3D::CreateFromStaticCollider(boxStatic);
    const Afire::UniquePtr<Afire::IShape3D> sphereShape = Afire::ShapeFactory3D::CreateSphere(center, radius);
    ASSERT_TRUE(boxShape);
    ASSERT_TRUE(sphereShape);

    EXPECT_EQ(Afire::StaticCollider3DOverlapsSphere(boxStatic, center, radius), true);
    EXPECT_EQ(Afire::NarrowPhase3D::Overlap(*boxShape, *sphereShape), true);
}

TEST(ShapeNarrowPhase3D, SphereSphereContact) {
    const Afire::UniquePtr<Afire::IShape3D> a = Afire::ShapeFactory3D::CreateSphere({0.0F, 0.0F, 0.0F}, 1.0F);
    const Afire::UniquePtr<Afire::IShape3D> b = Afire::ShapeFactory3D::CreateSphere({1.5F, 0.0F, 0.0F}, 1.0F);
    ASSERT_TRUE(a);
    ASSERT_TRUE(b);

    Afire::ContactManifold3D manifold{};
    EXPECT_TRUE(Afire::NarrowPhase3D::ComputeContact(*a, *b, manifold));
    EXPECT_TRUE(manifold.HasContact());
}

TEST(ShapeTypes, UniquePtrPolymorphism) {
    Afire::UniquePtr<Afire::IShape2D> shape = Afire::ShapeFactory2D::CreateBox(MakeBox2D(0.0F, 0.0F, 1.0F, 1.0F));
    ASSERT_TRUE(shape);
    EXPECT_EQ(shape->GetType(), Afire::ShapeType2D::Box);

    Afire::UniquePtr<Afire::IShape3D> shape3D =
            Afire::ShapeFactory3D::CreateSphere(Afire::Vector3::Zero, 0.5F);
    ASSERT_TRUE(shape3D);
    EXPECT_EQ(shape3D->GetType(), Afire::ShapeType3D::Sphere);
}
