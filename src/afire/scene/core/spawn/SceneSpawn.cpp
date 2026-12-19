#include "afire/scene/core/spawn/SceneSpawn.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/world/SpawnPointComponent.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/spawn/SpawnPointService.hpp"

#include <cstring>

namespace Afire {

SceneSpawnPose SpawnPointService::Resolve(const GameWorld& world, const char* spawnName) const noexcept {
    SceneSpawnPose out{};
    world.Entities().ForEachActive([&](GameObject* object) {
        if (out.found || object == nullptr) {
            return;
        }
        const SpawnPointComponent* spawnPoint = object->GetComponent<SpawnPointComponent>();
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
        if (const TransformComponent* transform = object->GetComponent<TransformComponent>()) {
            out.rotation = transform->GetLocalTransform().rotation;
        }
    });
    return out;
}

SceneSpawnPose FindSpawnPoint(const GameWorld& world, const char* spawnName) noexcept {
    static const SpawnPointService kDefaultService{};
    return kDefaultService.Resolve(world, spawnName);
}

}  // namespace Afire