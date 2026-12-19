#include "afire/ecs/components/tilemap/TilemapObjectSpawnComponent.hpp"

#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapObjectLayerComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/tilemap/TilemapObjectQuery.hpp"
#include "afire/scene/tilemap/TilemapObjectSpawnRegistry.hpp"

namespace Afire {

void TilemapObjectSpawnComponent::OnAttach(GameObject& owner) {
    if (!spawnOnAttach) {
        return;
    }
    SpawnFromLayers(owner, owner.GetWorld());
}

void TilemapObjectSpawnComponent::OnDetach(GameObject& owner) {
    ClearSpawned(owner.GetWorld());
}

void TilemapObjectSpawnComponent::ClearSpawned(GameWorld& world) noexcept {
    for (std::size_t i = 0; i < spawned.GetSize(); ++i) {
        if (spawned[i] != nullptr) {
            world.DestroyGameObject(spawned[i]);
        }
    }
    spawned.Clear();
}

void TilemapObjectSpawnComponent::RespawnAll(GameObject& owner, GameWorld& world) noexcept {
    ClearSpawned(world);
    SpawnFromLayers(owner, world);
}

void TilemapObjectSpawnComponent::SpawnFromLayers(GameObject& owner, GameWorld& world) noexcept {
    const TilemapObjectLayerComponent* objects = owner.GetComponent<TilemapObjectLayerComponent>();
    const TilemapComponent* tilemap = owner.GetComponent<TilemapComponent>();
    if (objects == nullptr || tilemap == nullptr) {
        return;
    }

    const TilemapGridFrame frame = TilemapGridFrame::FromTilemapObject(owner, *tilemap);
    const Array<TilemapObjectLayer>& layers = objects->GetObjectLayers();
    for (std::size_t li = 0; li < layers.GetSize(); ++li) {
        if (!layers[li].visible) {
            continue;
        }
        const Array<TilemapObjectMarker>& markers = layers[li].markers;
        for (std::size_t mi = 0; mi < markers.GetSize(); ++mi) {
            const TilemapObjectMarker& marker = markers[mi];
            if (marker.mode == TilemapObjectMarkerMode::GizmoOnly) {
                continue;
            }
            if (marker.typeId.IsEmpty()) {
                continue;
            }
            const TilemapObjectSpawnFn spawnFn = TilemapObjectSpawnRegistry::Default().Find(marker.typeId);
            if (spawnFn == nullptr) {
                continue;
            }
            if (GameObject* object = spawnFn(world, owner, marker, frame); object != nullptr) {
                spawned.PushBack(object);
            }
        }
    }
}

}  // namespace Afire
