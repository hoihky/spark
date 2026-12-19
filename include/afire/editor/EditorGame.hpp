#pragma once

#include "afire/demo/AfireEditorDemo.hpp"
#include "afire/engine/Game.hpp"

namespace Afire {

/** Standalone <c>IGame</c> entry for the <c>AfireEditor</c> executable. */
class EditorGame final : public Game {
public:
    void OnAttach(IEngineContext& context) override;
    void OnDetach() override;
    void OnUpdate(const FrameTiming& timing, IEngineContext& context) override;
    void OnRender(IRenderFrame& frame, IEngineContext& context) override;

private:
    AfireEditorDemo editorDemo{};
};

[[nodiscard]] UniquePtr<IGame> NewEditorGame();

}  // namespace Afire
