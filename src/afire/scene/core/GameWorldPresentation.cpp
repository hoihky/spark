#include "afire/scene/core/GameWorldPresentation.hpp"

#include "afire/scene/core/GameWorld.hpp"
#include "afire/ui/text/Font.hpp"

namespace Afire {

void GameWorldPresentation::Shutdown(GameWorld& world) {
    vfxSubsystem.Shutdown(world);
}

void GameWorldPresentation::SetUiFont(SharedPtr<Font> font) {
    uiFont = MoveTemp(font);
}

void GameWorldPresentation::SetUiBoldFont(SharedPtr<Font> font) {
    uiBoldFont = MoveTemp(font);
}

}  // namespace Afire
