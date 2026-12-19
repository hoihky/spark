#pragma once

namespace Afire {

class GameWorld;
class IEngineContext;
struct FrameTiming;

/**
 * AI frame pipeline: grid nav, navmesh, perception, then <c>AiAgentComponent</c> ticks.
 *
 * Prefer <c>Step(fixedDt)</c> / <c>EnableFixedStep</c> when aligning AI with physics fixed ticks
 * (OPEN_WORLD K7). <c>RunFrame</c> uses the fixed clock when enabled; otherwise one variable-dt step.
 */
class AiSubsystem final {
public:
    /**
     * One AI simulation step using <c>fixedDt</c> (or frame dt when fixed mode is off and called
     * from <c>RunFrame</c>). Advances grid nav, navmesh, perception, and agent ticks.
     */
    static void Step(GameWorld& world, float fixedDt, IEngineContext& context);

    /**
     * Enables accumulator-based fixed AI ticks (mirrors physics <c>EnableFixedStep</c>).
     * Pass <c>fixedDtSeconds &lt;= 0</c> via <c>DisableFixedStep</c> to return to variable dt.
     */
    static void EnableFixedStep(float fixedDtSeconds, int maxStepsPerFrame = 8) noexcept;
    static void DisableFixedStep() noexcept;

    [[nodiscard]] static bool IsFixedStepEnabled() noexcept;
    [[nodiscard]] static float GetFixedTimestepSeconds() noexcept;

    /**
     * Frame entry: when fixed step is enabled, runs 0..N <c>Step</c> calls from the accumulator;
     * otherwise a single step with <c>timing.deltaTimeSeconds</c>.
     */
    static void RunFrame(GameWorld& world, const FrameTiming& timing, IEngineContext& context);

    static void ProcessGridNav2D(GameWorld& world, float deltaTimeSeconds) noexcept;
    static void ProcessNavMesh(GameWorld& world) noexcept;
    static void ProcessPerception(GameWorld& world) noexcept;
};

}  // namespace Afire
