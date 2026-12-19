#include "afire/ecs/components/tilemap/TilemapAutotileComponent.hpp"

#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/tilemap/TileAutotileBake.hpp"

namespace Afire {

void TilemapAutotileComponent::RebuildRegion(GameObject& owner, const TilemapCellRegion& region) noexcept {
    TilemapComponent* tilemap = owner.GetComponent<TilemapComponent>();
    if (tilemap == nullptr || region.IsEmpty()) {
        return;
    }
    TilemapAutotileBaker{}.RebuildLayerRegion(*tilemap, layerIndex, region);
    rebuildRequested = false;
}

void TilemapAutotileComponent::RebuildIfNeeded(GameObject& owner) noexcept {
    if (!rebuildOnUpdate && !rebuildRequested) {
        return;
    }
    TilemapComponent* tilemap = owner.GetComponent<TilemapComponent>();
    if (tilemap == nullptr) {
        rebuildRequested = false;
        return;
    }
    TilemapAutotileBaker{}.RebuildLayer(*tilemap, layerIndex);
    rebuildRequested = false;
}

void TilemapAutotileComponent::PaintTile(
        GameObject& owner,
        const std::uint32_t x,
        const std::uint32_t y,
        const std::uint16_t paintTileId) noexcept {
    TilemapComponent* tilemap = owner.GetComponent<TilemapComponent>();
    if (tilemap == nullptr) {
        return;
    }
    tilemap->SetPaintTile(layerIndex, x, y, paintTileId);
    RequestRebuild();
    RebuildIfNeeded(owner);
}

void TilemapAutotileComponent::OnUpdate(
        const FrameTiming& /*timing*/,
        GameObject& owner,
        IEngineContext& /*context*/) {
    RebuildIfNeeded(owner);
}

}  // namespace Afire
