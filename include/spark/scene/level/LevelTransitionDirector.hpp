#pragma once

#include "spark/scene/core/load/SceneManager.hpp"
#include "spark/scene/core/spawn/SceneSpawn.hpp"
#include "spark/scene/level/LevelTransitionSpec.hpp"
#include "spark/scene/level/SceneLoadProgress.hpp"

#include "spark/core/Function.hpp"

namespace Spark {

class GameWorld;

/**
 * Fade → async load → spawn pose → fade-in coordinator for one active level at a time.
 * Persistent player / manager objects should keep <c>kInvalidSceneInstanceId</c>.
 */
class LevelTransitionDirector {
public:
    using TeleportPlayerFn = Function<void(const SceneSpawnPose&)>;

    void Reset() noexcept;

    void Bind(SceneManager& manager, GameWorld& world) noexcept;
    void SetTeleportPlayerCallback(TeleportPlayerFn fn);

    /** Starts fade-out; load begins when fade completes. */
    void Request(LevelTransitionSpec request);

    /** Call every frame; pumps scene assets while loading. */
    void Tick(const float deltaSeconds) noexcept;

    [[nodiscard]] bool IsIdle() const noexcept { return phase == Phase::Idle; }
    [[nodiscard]] bool IsBlockingInput() const noexcept { return phase != Phase::Idle; }
    [[nodiscard]] float GetFadeOverlayAlpha() const noexcept;
    [[nodiscard]] SceneInstanceId GetActiveSceneInstance() const noexcept { return activeInstanceId; }
    [[nodiscard]] const LevelTransitionSpec& GetActiveLevel() const noexcept { return activeLevel; }
    [[nodiscard]] SceneLoadProgress GetLoadProgress() const noexcept;

    void SetFadeDurations(const float outSeconds, const float inSeconds) noexcept;

    /** Sync director state after a synchronous boot load (no fade). */
    void AdoptLoadedLevel(LevelTransitionSpec level, SceneInstanceId instanceId) noexcept;

private:
    enum class Phase : std::uint8_t {
        Idle,
        FadeOut,
        Loading,
        FadeIn,
    };

    void BeginLoad() noexcept;
    void FinishTransition() noexcept;

    SceneManager* scenes = nullptr;
    GameWorld* world = nullptr;
    TeleportPlayerFn teleportPlayer{};

    Phase phase = Phase::Idle;
    LevelTransitionSpec pending{};
    LevelTransitionSpec activeLevel{};
    SceneInstanceId activeInstanceId = kInvalidSceneInstanceId;

    float fadeOutSeconds = 0.4F;
    float fadeInSeconds = 0.35F;
    float phaseTimer = 0.0F;
};

}  // namespace Spark