#include "afire/editor/EditorDefaultLayout.hpp"

#include "afire/ui/runtime/EditorLayoutStore.hpp"

namespace Afire::Editor {

void EditorDefaultLayout::ApplyTo(Ui::SceneEditorLayoutSettings& settings) noexcept {
    settings.leftDockWidthPx = kLeftWidthPx;
    settings.rightDockWidthPx = kRightWidthPx;
    settings.leftStackSplit = kLeftStackSplit;
    settings.sidebarWidthPx = kLeftWidthPx;
    Ui::SetSceneEditorSidebarWidthPx(kLeftWidthPx);
    Ui::SetSceneEditorSidebarSplit(kLeftStackSplit);
}

}  // namespace Afire::Editor
