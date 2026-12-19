#pragma once

#include "afire/editor/inspector/IInspectorWidget.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/core/Array.hpp"

namespace Afire::Editor {

/** Factory registry for component inspector strategies. */
class InspectorWidgetRegistry final {
public:
    InspectorWidgetRegistry();
    [[nodiscard]] const Array<UniquePtr<IInspectorWidget>>& GetWidgets() const noexcept { return widgets; }
    void PrepareFrameContext(const InspectorWidgetContext& ctx) noexcept;
    [[nodiscard]] bool HasAnyPendingEdits() const noexcept;

private:
    Array<UniquePtr<IInspectorWidget>> widgets{};
};

}  // namespace Afire::Editor
