#include "spark/scene/level/LevelMapRuntime.hpp"

#include "spark/ecs/components/physics/3d/BoxCollider3DComponent.hpp"
#include "spark/ecs/components/physics/3d/CapsuleCollider3DComponent.hpp"
#include "spark/ecs/components/physics/3d/SphereCollider3DComponent.hpp"
#include "spark/ecs/components/physics/3d/MeshCollider3DComponent.hpp"
#include "spark/ecs/components/physics/3d/Rigidbody3DComponent.hpp"
#include "spark/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/physics/3d/CollisionFilter3D.hpp"
#include "spark/ecs/components/physics/3d/Projectile3DComponent.hpp"
#include "spark/ecs/components/world/EnemySpawnPoint3DComponent.hpp"
#include "spark/ecs/components/world/LevelPresentationComponent.hpp"
#include "spark/physics/3d/PhysicsQueries3D.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/load/SceneManager.hpp"

namespace Spark {

void LevelMapRuntime::FinalizeLoadedMap(
        GameWorld& world,
        PhysicsSubsystem& physics,
        const SceneInstanceId instanceId,
        SceneManager* scenes) noexcept {
    if (instanceId == kInvalidSceneInstanceId) {
        return;
    }
    world.Entities().ForEach([&](GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != instanceId) {
            return;
        }
        if (auto* box = object->GetComponent<BoxCollider3DComponent>()) {
            box->SetCategoryBits(CollisionFilter3D::LayerBit(PhysicsLayers3D::Environment));
            box->SetMaskBits(CollisionFilter3D::AllLayersMask());
        }
        if (auto* meshCol = object->GetComponent<MeshCollider3DComponent>()) {
            meshCol->SetCategoryBits(CollisionFilter3D::LayerBit(PhysicsLayers3D::Environment));
            meshCol->SetMaskBits(CollisionFilter3D::AllLayersMask());
        }
        if (auto* trigger = object->GetComponent<TriggerVolume3DComponent>()) {
            trigger->SetCategoryBits(CollisionFilter3D::LayerBit(PhysicsLayers3D::Trigger));
            trigger->SetMaskBits(CollisionFilter3D::LayerBit(PhysicsLayers3D::Player));
        }

        const Rigidbody3DComponent* rb = object->GetComponent<Rigidbody3DComponent>();
        const MeshComponent* mesh = object->GetComponent<MeshComponent>();
        if (mesh != nullptr && static_cast<bool>(mesh->GetMesh()) && rb != nullptr
            && rb->GetBodyType() == RigidbodyBodyType3D::Static
            && object->GetComponent<BoxCollider3DComponent>() == nullptr
            && object->GetComponent<MeshCollider3DComponent>() == nullptr
            && object->GetComponent<SphereCollider3DComponent>() == nullptr
            && object->GetComponent<CapsuleCollider3DComponent>() == nullptr) {
            auto* imported = object->AddComponent<MeshCollider3DComponent>(Vector3::Zero);
            imported->SetCategoryBits(CollisionFilter3D::LayerBit(PhysicsLayers3D::Environment));
            imported->SetMaskBits(CollisionFilter3D::AllLayersMask());
        }
    });
    physics.GetQueries3D().RebuildStatics(world);
    physics.GetQueries3D().RebuildDynamics(world);
    if (scenes != nullptr) {
        BindInstanceGameplayServices(world, physics.GetQueries3D(), instanceId, *scenes);
    }
}

void LevelMapRuntime::BindInstanceGameplayServices(
        GameWorld& world,
        PhysicsQueryWorld3D& queries,
        const SceneInstanceId instanceId,
        SceneManager& scenes) noexcept {
  if (instanceId == kInvalidSceneInstanceId) {
        return;
    }
    BindEnemySpawnPointsInInstance(world, instanceId, scenes);
    world.Entities().ForEach([&](GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != instanceId) {
            return;
        }
        if (auto* projectile = object->GetComponent<Projectile3DComponent>()) {
            projectile->BindQueries(queries);
        }
    });
}

void LevelMapRuntime::ApplyPresentationFromMap(
        GameWorld& world,
        const SceneInstanceId instanceId,
        LevelTransitionSpec& spec) noexcept {
    if (instanceId == kInvalidSceneInstanceId) {
        return;
    }
    world.Entities().ForEach([&](GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != instanceId) {
            return;
        }
        const auto* presentation = object->GetComponent<LevelPresentationComponent>();
        if (presentation == nullptr) {
            return;
        }
        spec.lightingProfile = presentation->GetLightingProfile();
        spec.enableIbl = presentation->GetEnableIbl();
        if (presentation->GetExposureOverride() > 0.0F) {
            spec.exposureOverride = presentation->GetExposureOverride();
        }
    });
}

}  // namespace Spark