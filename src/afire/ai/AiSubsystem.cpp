#include "afire/ai/AiSubsystem.hpp"

#include "afire/ai/NavigationSubsystem.hpp"
#include "afire/ai/PerceptionSubsystem.hpp"
#include "afire/ecs/components/ai/AiAgentComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/physics/3d/simulation/PhysicsFixedStepClock.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace Afire {
namespace {

PhysicsFixedStepClock& AiFixedClock() noexcept {
    static PhysicsFixedStepClock clock{};
    return clock;
}

FrameTiming MakeStepTiming(const float stepDt, const FrameTiming& source) noexcept {
    FrameTiming stepTiming = source;
    stepTiming.deltaTimeSeconds = stepDt;
    return stepTiming;
}

}  // namespace

void AiSubsystem::ProcessGridNav2D(GameWorld& world, float deltaTimeSeconds) noexcept {
    ProcessGridNavAgents2D(world, deltaTimeSeconds);
}

void AiSubsystem::ProcessNavMesh(GameWorld& world) noexcept {
    ProcessNavMeshAgents(world);
}

void AiSubsystem::ProcessPerception(GameWorld& world) noexcept {
    ProcessPerceptionSensors(world);
}

void AiSubsystem::EnableFixedStep(const float fixedDtSeconds, const int maxStepsPerFrame) noexcept {
    AiFixedClock().SetFixedTimestepSeconds(fixedDtSeconds);
    AiFixedClock().SetMaxStepsPerFrame(maxStepsPerFrame);
}

void AiSubsystem::DisableFixedStep() noexcept {
    AiFixedClock().SetFixedTimestepSeconds(0.0F);
    AiFixedClock().ResetAccumulator();
}

bool AiSubsystem::IsFixedStepEnabled() noexcept {
    return AiFixedClock().GetFixedTimestepSeconds() > 0.0F;
}

float AiSubsystem::GetFixedTimestepSeconds() noexcept {
    return AiFixedClock().GetFixedTimestepSeconds();
}

void AiSubsystem::Step(GameWorld& world, const float fixedDt, IEngineContext& context) {
    if (fixedDt <= 0.0F) {
        return;
    }
    FrameTiming stepTiming{};
    stepTiming.deltaTimeSeconds = fixedDt;

    world.BeginDeferredDestroyScope();
    ProcessGridNav2D(world, fixedDt);
    ProcessNavMesh(world);
    ProcessPerception(world);
    world.Entities().ForEachActive([&](GameObject* o) {
        if (o == nullptr) {
            return;
        }
        AiAgentComponent* agent = o->GetComponent<AiAgentComponent>();
        if (agent == nullptr || !agent->IsEnabled()) {
            return;
        }
        agent->SubsystemTick(stepTiming, *o, context);
    });
    world.EndDeferredDestroyScope();
    world.FlushPendingDestroyGameObjects();
}

void AiSubsystem::RunFrame(GameWorld& world, const FrameTiming& timing, IEngineContext& context) {
    PhysicsFixedStepClock& clock = AiFixedClock();
    const int steps = clock.BeginFrame(timing.deltaTimeSeconds);
    if (steps <= 0) {
        return;
    }
    for (int i = 0; i < steps; ++i) {
        const float stepDt = clock.GetStepDeltaSeconds();
        if (stepDt <= 0.0F) {
            continue;
        }
        if (IsFixedStepEnabled()) {
            Step(world, stepDt, context);
        } else {
            // Variable-dt path: preserve original frame timing metadata for agents.
            const FrameTiming stepTiming = MakeStepTiming(stepDt, timing);
            world.BeginDeferredDestroyScope();
            ProcessGridNav2D(world, stepDt);
            ProcessNavMesh(world);
            ProcessPerception(world);
            world.Entities().ForEachActive([&](GameObject* o) {
                if (o == nullptr) {
                    return;
                }
                AiAgentComponent* agent = o->GetComponent<AiAgentComponent>();
                if (agent == nullptr || !agent->IsEnabled()) {
                    return;
                }
                agent->SubsystemTick(stepTiming, *o, context);
            });
            world.EndDeferredDestroyScope();
            world.FlushPendingDestroyGameObjects();
        }
    }
}

}  // namespace Afire
