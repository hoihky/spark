#include "spark/gameplay/fps/FpsPlayerPawn.hpp"

#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "spark/ecs/components/gameplay/WeaponLoadout3DComponent.hpp"
#include "spark/ecs/components/physics/3d/CharacterController3DComponent.hpp"
#include "spark/ecs/components/world/LastCheckpoint3DComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/physics/3d/CollisionFilter3D.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"
#include "spark/scene/mesh/Mesh.hpp"

namespace Spark {

void FpsPlayerPawn::SpawnPersistent(GameWorld& world) noexcept {
    GameObject* object = world.Entities().Create();
    object->GetName() = Utf8String("FpsPlayer");
    object->SetSceneInstanceId(kInvalidSceneInstanceId);
    handle = object->GetHandle();
    transform = object->AddComponent<TransformComponent>();
    transform->SetTranslation({0.0F, 1.0F, -6.0F});
    controller = object->AddComponent<CharacterController3DComponent>(0.38F, Vector3{0.0F, 0.92F, 0.0F});
    controller->SetStepOffset(0.22F);
    controller->SetCategoryBits(CollisionFilter3D::LayerBit(PhysicsLayers3D::Player));
    controller->SetMaskBits(
            CollisionFilter3D::LayerBit(PhysicsLayers3D::Environment)
            | CollisionFilter3D::LayerBit(PhysicsLayers3D::Enemy));

    SharedPtr<Mesh> marker = MakeShared<Mesh>(Utf8String("FpsPlayerMarker"));
    *marker = Mesh::CreateSkySphere(0.22F, 8, 12);
    object->AddComponent<MeshComponent>(marker, SceneMeshSlot::Custom, Vector3{0.3F, 0.78F, 0.95F});

    weapon = object->AddComponent<HitscanWeapon3DComponent>();
    WeaponLoadout3DComponent* loadout = object->AddComponent<WeaponLoadout3DComponent>();
    loadout->InitializeDefaultSlot("rifle");
    if (weapon != nullptr) {
        loadout->TryEquipSlot(0, *weapon);
    }
    object->AddComponent<LastCheckpoint3DComponent>();

    locomotion.Bind(transform, controller);
}

void FpsPlayerPawn::Destroy(GameWorld& world) noexcept {
    if (GameObject* object = TryResolve(world)) {
        world.DestroyGameObject(object);
    }
    handle = EntityHandle::Null();
    transform = nullptr;
    controller = nullptr;
    weapon = nullptr;
}

GameObject* FpsPlayerPawn::TryResolve(GameWorld& world) const noexcept {
    return world.TryResolve(handle);
}

void FpsPlayerPawn::Teleport(const Vector3& feetPosition, const Quaternion& rotation) noexcept {
    if (transform == nullptr) {
        return;
    }
    locomotion.SetFeetPose(feetPosition, rotation);
}

}  // namespace Spark
