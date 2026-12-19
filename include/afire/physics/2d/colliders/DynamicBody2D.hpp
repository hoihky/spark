#pragma once

#include "afire/core/Array.hpp"
#include "afire/ecs/components/physics/2d/BoxCollider2DComponent.hpp"
#include "afire/ecs/components/physics/2d/CircleCollider2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/physics/2d/colliders/DynamicCollider2D.hpp"

namespace Afire {

class GameWorld;

/** ECS handles for one integrated dynamic 2D rigidbody collider. */
struct DynamicBody2D {
    GameObject* object = nullptr;
    TransformComponent* transform = nullptr;
    Rigidbody2DComponent* rb = nullptr;
    BoxCollider2DComponent* box = nullptr;
    CircleCollider2DComponent* circle = nullptr;
    DynamicCollider2D collider{};
};

/** Rebuilds <c>body.collider</c> from the attached box or circle component. */
void RefreshDynamicBody2D(DynamicBody2D& body) noexcept;

/** Appends dynamic rigidbodies and static/kinematic trigger colliders for overlap queries. */
void CollectDynamicBodies2D(GameWorld& world, Array<DynamicBody2D>& out);

}  // namespace Afire
