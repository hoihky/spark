#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/ecs/GameComponent.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"

namespace Spark {

class GameWorld;

class GameObject;
class SceneManager;

/** Spawns a prefab scene at this transform (waves / map start). Requires <c>BindSceneManager</c>. */
class EnemySpawnPoint3DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::EnemySpawnPoint3D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) override;

    void BindSceneManager(SceneManager& manager) noexcept { sceneManager = &manager; }

    void SetPrefabPath(const char* path) noexcept { prefabPath = Utf8String(path != nullptr ? path : ""); }
    [[nodiscard]] const Utf8String& GetPrefabPath() const noexcept { return prefabPath; }

    void SetSpawnOnMapStart(bool value) noexcept { spawnOnMapStart = value; }
    [[nodiscard]] bool GetSpawnOnMapStart() const noexcept { return spawnOnMapStart; }
    void SetWaveCount(int count) noexcept { waveCount = count > 0 ? count : 1; }
    [[nodiscard]] int GetWaveCount() const noexcept { return waveCount; }
    void SetSpawnIntervalSeconds(float seconds) noexcept { spawnIntervalSeconds = seconds > 0.01F ? seconds : 0.01F; }
    [[nodiscard]] float GetSpawnIntervalSeconds() const noexcept { return spawnIntervalSeconds; }

    void SetEnabled(bool value) noexcept { enabled = value; }

    void RespawnWave(GameObject& owner) noexcept;

    [[nodiscard]] const Array<GameObject*>& GetSpawnedRoots() const noexcept { return spawnedRoots; }

private:
    void TrySpawnTick(GameObject& owner, float deltaSeconds) noexcept;
    void SpawnOnce(GameObject& owner) noexcept;

    SceneManager* sceneManager = nullptr;
    Utf8String prefabPath{};
    Array<GameObject*> spawnedRoots{};
    float spawnTimer = 0.0F;
    int spawnedWaves = 0;
    int waveCount = 1;
    float spawnIntervalSeconds = 0.0F;
    bool spawnOnMapStart = true;
    bool mapStartHandled = false;
    bool enabled = true;
};

void BindEnemySpawnPointsInInstance(
        class GameWorld& world,
        SceneInstanceId instanceId,
        SceneManager& scenes) noexcept;

}  // namespace Spark