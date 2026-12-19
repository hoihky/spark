#include "afire/ui/imgui/ImGuiLayerRegistry.hpp"

namespace Afire {

namespace {
IImGuiLayer* gActiveLayer = nullptr;
}  // namespace

void SetActiveImGuiLayer(IImGuiLayer* const layer) noexcept {
    gActiveLayer = layer;
}

IImGuiLayer* GetActiveImGuiLayer() noexcept {
    return gActiveLayer;
}

}  // namespace Afire
