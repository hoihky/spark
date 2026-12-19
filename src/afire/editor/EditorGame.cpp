#include "afire/editor/EditorGame.hpp"

#include "afire/demo/DemoGuiFrame.hpp"
#include "afire/engine/Engine.hpp"
#include "afire/ui/Ui.hpp"
#include "afire/ui/runtime/UiScene.hpp"

namespace Afire {

void EditorGame::OnAttach(IEngineContext& context) {
    Afire::Ui::SceneEditorLayoutSettings layout{};
    (void)Afire::Ui::TryLoadSceneEditorLayout(layout);
    Afire::Ui::SetActiveUiThemePreset(layout.guiTheme);
    DemoGui::ActivateDearImGuiDemoUi(context);
    GetScene().SetSpatialPartitionKind(ScenePartitionKind::BoundingVolumeHierarchy);
    context.GetInput().SetCursorCaptured(false);
    editorDemo.Load(GetScene(), context);
}

void EditorGame::OnDetach() {
    editorDemo.Unload(GetScene());
}

void EditorGame::OnUpdate(const FrameTiming& timing, IEngineContext& context) {
    editorDemo.Simulate(timing, GetScene(), context);
    Game::OnUpdate(timing, context);
}

void EditorGame::OnRender(IRenderFrame& /*frame*/, IEngineContext& context) {
    editorDemo.Render(GetScene(), context);
}

UniquePtr<IGame> NewEditorGame() {
    return Engine::NewGame<EditorGame>();
}

}  // namespace Afire
