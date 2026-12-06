#include "spark/ecs/components/world/EnemySpawnPoint3DComponent.hpp"

#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/scene/assets/ScenePathResolver.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"
#include "spark/scene/core/load/SceneManager.hpp"
#include "spark/scene/prefab/PrefabInstantiator.hpp"

namespace Spark {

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

}  // namespace Spark