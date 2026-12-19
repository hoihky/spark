#include <gtest/gtest.h>

#include "afire/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "afire/ecs/components/physics/3d/PhysicsLayer3DComponent.hpp"
#include "afire/physics/3d/CollisionFilter3D.hpp"
#include "afire/physics/3d/colliders/PhysicsCollider3DFilter.hpp"
#include "afire/scene/core/GameWorld.hpp"

TEST(PhysicsCollider3DFilterTest, BoxColliderBitsOverrideLayerComponent) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    object->AddComponent<Afire::PhysicsLayer3DComponent>()->SetCategoryBits(0x00FFu);
    auto* box = object->AddComponent<Afire::BoxCollider3DComponent>();
    box->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));

    const Afire::ColliderFilter filter = Afire::PhysicsCollider3DFilter::Resolve(*object);
    EXPECT_EQ(filter.categoryBits, Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Enemy));
}

TEST(PhysicsCollider3DFilterTest, MaskBitsComeFromShapeColliderNotLayer) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    object->AddComponent<Afire::PhysicsLayer3DComponent>()->SetMaskBits(0x00FFu);
    auto* box = object->AddComponent<Afire::BoxCollider3DComponent>();
    box->SetMaskBits(0x000Fu);

    const Afire::ColliderFilter filter = Afire::PhysicsCollider3DFilter::Resolve(*object);
    EXPECT_EQ(filter.maskBits, 0x000Fu);
}

TEST(PhysicsCollider3DFilterTest, LayerComponentUsedWhenNoShapeCollider) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    auto* layer = object->AddComponent<Afire::PhysicsLayer3DComponent>();
    layer->SetCategoryBits(Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));

    const Afire::ColliderFilter filter = Afire::PhysicsCollider3DFilter::Resolve(*object);
    EXPECT_EQ(filter.categoryBits, Afire::CollisionFilter3D::LayerBit(Afire::PhysicsLayers3D::Environment));
}
