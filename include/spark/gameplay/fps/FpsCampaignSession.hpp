#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/UniquePtr.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/demo/DemoHelpHud.hpp"
#include "spark/gameplay/fps/FpsCampaignSave.hpp"
#include "spark/gameplay/fps/FpsEncounterDirector.hpp"
#include "spark/gameplay/fps/FpsPlayerPawn.hpp"
#include "spark/physics/PhysicsSubsystem.hpp"
#include "spark/scene/core/load/SceneManager.hpp"
#include "spark/scene/level/LevelMapRuntime.hpp"
#include "spark/scene/level/LevelTransitionDirector.hpp"
#include "spark/scene/level/LevelTransitionSpec.hpp"

namespace Spark {

class IEngineContext;
class Scene;
struct FrameTiming;

/** End-to-end FPS campaign loop (maps, player, weapons, saves, encounters). */
class FpsCampaignSession final {
public:
    void Start(GameWorld& world, IEngineContext& context);
    void Shutdown(GameWorld& world);

    void TickSimulation(const FrameTiming& timing, IEngineContext& context, GameWorld& world, Scene& scene);
    void SubmitFrame(Scene& scene, GameWorld& world, IEngineContext& context);

    DemoHelpHud& GetHelpHud() noexcept { return helpHud; }

private:
    void ConfigurePhysics() noexcept;
    void LoadBootOrSavedMap(GameWorld& world);
    [[nodiscard]] SceneInstanceId LoadMapAbsolute(const char* absoluteScenePath, const Utf8String& logicalPath);
    void FinalizeMapInstance(const SceneInstanceId instanceId) noexcept;
    void BindRequireInteractPortals(GameWorld& world, SceneInstanceId instanceId) noexcept;
    void SyncMapInstanceFromDirector() noexcept;
    void EnsureActiveMapLoaded(GameWorld& world);
    void SpawnWeaponFeedback(GameWorld& world, const Vector3& eye, const Vector3& forward, const Vector3& impactWorld);
    void TeleportPlayerToSpawn(const char* spawnName) noexcept;
    [[nodiscard]] SceneInstanceId ActiveMapInstance() const noexcept;
    void PollPortals(GameWorld& world) noexcept;
    void TryCheckpointSave(IInput& input, GameWorld& world) noexcept;
    void UpdateHelpDetail() noexcept;
    void AppendActiveObjectiveLine(Utf8String& out) const noexcept;
    void RequestLevelTransition(const LevelTransitionSpec& spec) noexcept;
    void CompleteObjectiveId(const char* objectiveId) noexcept;
    void ApplyPersistedObjectives(GameWorld& world, SceneInstanceId instanceId) noexcept;
    void MaybeCompleteObjectivesForDestination(const Utf8String& destinationScenePath) noexcept;
    [[nodiscard]] bool IsObjectivePersistedComplete(const char* objectiveId) const noexcept;
    [[nodiscard]] Utf8String FindNearbyInteractPrompt(GameWorld& world) const noexcept;

    UniquePtr<SceneManager> sceneManager{};
    LevelTransitionDirector levelDirector{};
    LevelMapRuntime mapRuntime{};
    LevelTransitionSpec presentation{};

    PhysicsSubsystem physics{};
    FpsPlayerPawn player{};
    FpsEncounterDirector encounters{};
    FpsCampaignSave checkpoint{};

    DemoHelpHud helpHud{};
    SceneInstanceId mapInstanceId = kInvalidSceneInstanceId;
    SceneInstanceId physicsFinalizedInstance = kInvalidSceneInstanceId;
    Utf8String lastShotLabel{};
    float sceneTimeSeconds = 0.0F;
    float muzzleFlashAlpha = 0.0F;
    float hitFlashAlpha = 0.0F;
    Utf8String helpDetailLine{};
    Utf8String baseControlHints{};
    Array<Utf8String> completedObjectiveIds{};
    bool mapLoadFailed = false;
};

}  // namespace Spark
