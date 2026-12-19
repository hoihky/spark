#pragma once

#include "afire/ecs/components/physics/3d/PhysicsMaterial3DComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/physics/core/ColliderMaterial.hpp"

namespace Afire {

inline ColliderMaterial MaterialFromGameObject3D(const GameObject& object) noexcept {
    ColliderMaterial material{};
    if (const PhysicsMaterial3DComponent* mat = object.GetComponent<PhysicsMaterial3DComponent>()) {
        material.isDefined = true;
        material.restitution = mat->GetRestitution();
        material.staticFriction = mat->GetStaticFriction();
        material.dynamicFriction = mat->GetDynamicFriction();
    }
    return material;
}

}  // namespace Afire
