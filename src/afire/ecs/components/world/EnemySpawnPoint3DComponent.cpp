#include "afire/ecs/components/world/EnemySpawnPoint3DComponent.hpp"

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/assets/ScenePathResolver.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/core/load/SceneManager.hpp"
#include "afire/scene/prefab/PrefabInstantiator.hpp"

namespace Afire {

void EnemySpawnPoint3DComponent::SpawnOnce(GameObject& owner) noexcept {
    if (sceneManager == nullptr || prefabPath.IsEmpty()) {
        return;
    }
    const TransformComponent* tr = owner.GetComponent<TransformComponent>();
    if (tr == nullptr) {
        return;
    }
    const Utf8String resolved = ScenePathResolver::ResolveReadablePath(prefabPath.CStr());
    if (resolved.IsEmpty()) {
        return;
    }

    PrefabInstantiateOptions options{};
    options.additive = true;
    options.assetsRoot = ScenePathResolver::AssetsRoot();
    options.position = tr->GetLocalTransform().translation;
    options.rotation = tr->GetLocalTransform().rotation;
    options.parent = owner.GetParent();

    const PrefabInstantiateResult result = sceneManager->InstantiatePrefab(resolved.CStr(), options);
    if (!result.ready) {
        return;
    }
    for (std::size_t i = 0; i < result.rootObjects.GetSize(); ++i) {
        if (result.rootObjects[i] != nullptr) {
            spawnedRoots.PushBack(result.rootObjects[i]);
        }
    }
}

void EnemySpawnPoint3DComponent::TrySpawnTick(GameObject& owner, const float deltaSeconds) noexcept {
    if (!enabled || waveCount <= 0 || spawnedWaves >= waveCount) {
        return;
    }
    if (spawnIntervalSeconds <= 0.0F) {
        SpawnOnce(owner);
        ++spawnedWaves;
        return;
    }
    spawnTimer += deltaSeconds;
    if (spawnTimer < spawnIntervalSeconds) {
        return;
    }
    spawnTimer = 0.0F;
    SpawnOnce(owner);
    ++spawnedWaves;
}

void EnemySpawnPoint3DComponent::OnUpdate(
        const FrameTiming& timing,
        GameObject& owner,
        IEngineContext& /*context*/) {
    if (!enabled || sceneManager == nullptr) {
        return;
    }
    if (spawnOnMapStart && !mapStartHandled) {
        mapStartHandled = true;
        SpawnOnce(owner);
        spawnedWaves = 1;
        return;
    }
    TrySpawnTick(owner, timing.deltaTimeSeconds);
}

void EnemySpawnPoint3DComponent::RespawnWave(GameObject& owner) noexcept {
    spawnedWaves = 0;
    spawnTimer = 0.0F;
    mapStartHandled = false;
    TrySpawnTick(owner, 0.0F);
}

void BindEnemySpawnPointsInInstance(
        GameWorld& world,
        const SceneInstanceId instanceId,
        SceneManager& scenes) noexcept {
    world.Entities().ForEach([&](GameObject* object) {
        if (object == nullptr || object->GetSceneInstanceId() != instanceId) {
            return;
        }
        if (auto* spawn = object->GetComponent<EnemySpawnPoint3DComponent>()) {
            spawn->BindSceneManager(scenes);
        }
    });
}

}  // namespace Afire