#pragma once

#include "afire/engine/FrameTiming.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/engine/IRenderFrame.hpp"

namespace Afire {

class Scene;

/**
 * Game contract — implement or inherit Game for application logic (Dependency Inversion).
 */
class IGame {
public:
    virtual ~IGame() = default;

    /** When the game owns a <c>Scene</c> (e.g. <c>Afire::Game</c>), return it for engine binding. */
    [[nodiscard]] virtual Scene* TryGetOwnedScene() noexcept { return nullptr; }

    /** Called once after the engine has created window, renderer, and input. */
    virtual void OnAttach(IEngineContext& context) = 0;

    /** Called once when the loop exits before subsystems shut down. */
    virtual void OnDetach() = 0;

    /** Fixed-order: input was polled; use context for keys. Simulation / gameplay. */
    virtual void OnUpdate(const FrameTiming& timing, IEngineContext& context) = 0;

    /** Called after OnUpdate, before the frame is presented. */
    virtual void OnRender(IRenderFrame& frame, IEngineContext& context) = 0;
};

}  // namespace Afire
