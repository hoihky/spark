#include "afire/ecs/components/tilemap/TilemapTileAnimatorComponent.hpp"

namespace Afire {

void TilemapTileAnimatorComponent::OnUpdate(
        const FrameTiming& timing,
        GameObject& /*owner*/,
        IEngineContext& /*context*/) {
    if (!playing) {
        return;
    }
    animationTimeSeconds += timing.deltaTimeSeconds;
}

}  // namespace Afire
