#include "afire/ui/runtime/UiToolkitSettings.hpp"

#include "afire/ui/runtime/UiSystem.hpp"

namespace Afire::Ui {

UiBackendKind UiToolkitSettings::preferred = UiBackendKind::AfireNative;

UiBackendKind UiToolkitSettings::GetPreferred() noexcept {
    return preferred;
}

void UiToolkitSettings::SetPreferred(const UiBackendKind kind) noexcept {
    preferred = kind;
    UiSystem::Get().SetActiveBackend(kind);
}

bool UiToolkitSettings::ShouldProcessAfireUiInput() noexcept {
    return GetPreferred() == UiBackendKind::AfireNative;
}

}  // namespace Afire::Ui
