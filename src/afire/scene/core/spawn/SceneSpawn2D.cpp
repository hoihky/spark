#include "afire/scene/core/spawn/SceneSpawn2D.hpp"

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/world/SpawnPoint2DComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/spawn/SpawnPoint2DService.hpp"

#include <cmath>
#include <cstring>

namespace Afire {

namespace {

[[nodiscard]] float FacingFromTransform(const TransformComponent& transform) noexcept {
    const Quaternion rotation = transform.GetLocalTransform().rotation;
    const float siny = 2.0F * (rotation.w * rotation.z + rotation.x * rotation.y);
    const float cosy = 1.0F - 2.0F * (rotation.y * rotation.y + rotation.z * rotation.z);
    return std::atan2(siny, cosy);
}

}  // namespace

SceneSpawnPose2D SpawnPoint2DService::Resolve(const GameWorld& world, const char* spawnName) const noexcept {
    SceneSpawnPose2D out{};
    world.Entities().ForEachActive([&](GameObject* object) {
        if (out.found || object == nullptr) {
            return;
        }
        const SpawnPoint2DComponent* spawnPoint = object->GetComponent<SpawnPoint2DComponent>();
        if (spawnPoint == nullptr) {
            return;
        }
        if (spawnName != nullptr && spawnName[0] != '\0' &&
            std::strcmp(spawnPoint->GetSpawnName().CStr(), spawnName) != 0) {
            return;
        }
        out.found = true;
        out.object = object;
        out.component = spawnPoint;
        out.position = object->GetWorldMatrix().TranslationVector();
        out.teamId = spawnPoint->GetTeamId();
        if (spawnPoint->GetUseTransformFacing()) {
            if (const TransformComponent* transform = object->GetComponent<TransformComponent>()) {
                out.facingRadians = FacingFromTransform(*transform);
            }
        } else {
            out.facingRadians = spawnPoint->GetFacingRadians();
        }
    });
    return out;
}

SceneSpawnPose2D FindSpawnPoint2D(const GameWorld& world, const char* spawnName) noexcept {
    static const SpawnPoint2DService kDefaultService{};
    return kDefaultService.Resolve(world, spawnName);
}

}  // namespace Afire