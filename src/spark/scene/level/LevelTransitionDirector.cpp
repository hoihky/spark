#include "spark/scene/level/LevelTransitionDirector.hpp"

#include "spark/core/Utility.hpp"
#include "spark/scene/assets/ScenePathResolver.hpp"
#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/spawn/SceneSpawn.hpp"

#include <algorithm>

namespace Spark {

void LevelTransitionDirector::Reset() noexcept {
    phase = Phase::Idle;
    pending = {};
    activeLevel = {};
    activeInstanceId = kInvalidSceneInstanceId;
    phaseTimer = 0.0F;
}

void LevelTransitionDirector::Bind(SceneManager& manager, GameWorld& worldIn) noexcept {
    scenes = &manager;
    world = &worldIn;
}

void LevelTransitionDirector::SetTeleportPlayerCallback(TeleportPlayerFn fn) {
    teleportPlayer = MoveTemp(fn);
}

void LevelTransitionDirector::SetFadeDurations(const float outSeconds, const float inSeconds) noexcept {
    fadeOutSeconds = std::max(0.01F, outSeconds);
    fadeInSeconds = std::max(0.01F, inSeconds);
}

void LevelTransitionDirector::AdoptLoadedLevel(
        LevelTransitionSpec level,
        const SceneInstanceId instanceId) noexcept {
    pending = {};
    activeLevel = MoveTemp(level);
    activeInstanceId = instanceId;
    phase = Phase::Idle;
    phaseTimer = 0.0F;
}

void LevelTransitionDirector::Request(LevelTransitionSpec request) {
    if (scenes == nullptr || world == nullptr || request.scenePath.IsEmpty()) {
        return;
    }
    if (phase != Phase::Idle) {
        return;
    }
    pending = MoveTemp(request);
    phase = Phase::FadeOut;
    phaseTimer = 0.0F;
}

float LevelTransitionDirector::GetFadeOverlayAlpha() const noexcept {
    switch (phase) {
        case Phase::FadeOut: {
            const float t = fadeOutSeconds > 0.0F ? std::clamp(phaseTimer / fadeOutSeconds, 0.0F, 1.0F) : 1.0F;
            return t;
        }
        case Phase::Loading:
            return 1.0F;
        case Phase::FadeIn: {
            const float t = fadeInSeconds > 0.0F ? std::clamp(phaseTimer / fadeInSeconds, 0.0F, 1.0F) : 1.0F;
            return 1.0F - t;
        }
        case Phase::Idle:
        default:
            return 0.0F;
    }
}

SceneLoadProgress LevelTransitionDirector::GetLoadProgress() const noexcept {
    SceneLoadProgress progress{};
    if (scenes == nullptr || phase != Phase::Loading || activeInstanceId == kInvalidSceneInstanceId) {
        progress.ready = phase == Phase::FadeIn || phase == Phase::Idle;
        progress.normalized = progress.ready ? 1.0F : 0.0F;
        return progress;
    }
    progress = scenes->GetLoadProgress(activeInstanceId);
    return progress;
}

void LevelTransitionDirector::BeginLoad() noexcept {
    if (scenes == nullptr || pending.scenePath.IsEmpty()) {
        phase = Phase::Idle;
        return;
    }
    SceneLoadOptions options{};
    options.additive = false;
    options.assetsRoot = ScenePathResolver::AssetsRoot();
    options.sceneName = pending.scenePath;
    activeLevel = pending;
    pending = {};
    const Utf8String resolved = ScenePathResolver::ResolveReadablePath(activeLevel.scenePath.CStr());
    if (resolved.IsEmpty() || !ScenePathResolver::FileExists(resolved.CStr())) {
        phase = Phase::Idle;
        activeInstanceId = kInvalidSceneInstanceId;
        return;
    }
    activeInstanceId = scenes->BeginLoadSceneAsync(resolved.CStr(), options);
    phase = Phase::Loading;
    phaseTimer = 0.0F;
}

void LevelTransitionDirector::FinishTransition() noexcept {
    if (world != nullptr && teleportPlayer) {
        const SceneSpawnPose pose = FindSpawnPoint(*world, activeLevel.spawnPointName.CStr());
        if (pose.found) {
            teleportPlayer(pose);
        }
    }
    phase = Phase::FadeIn;
    phaseTimer = 0.0F;
}

void LevelTransitionDirector::Tick(const float deltaSeconds) noexcept {
    if (scenes == nullptr || world == nullptr || phase == Phase::Idle) {
        return;
    }
    phaseTimer += deltaSeconds;
    switch (phase) {
        case Phase::FadeOut:
            if (phaseTimer >= fadeOutSeconds) {
                BeginLoad();
            }
            break;
        case Phase::Loading:
            scenes->Pump();
            if (activeInstanceId != kInvalidSceneInstanceId && scenes->HasSceneFailed(activeInstanceId)) {
                Reset();
                break;
            }
            if (activeInstanceId != kInvalidSceneInstanceId && scenes->IsSceneReady(activeInstanceId)) {
                FinishTransition();
            }
            break;
        case Phase::FadeIn:
            if (phaseTimer >= fadeInSeconds) {
                phase = Phase::Idle;
                phaseTimer = 0.0F;
            }
            break;
        case Phase::Idle:
            break;
    }
}

}  // namespace Spark