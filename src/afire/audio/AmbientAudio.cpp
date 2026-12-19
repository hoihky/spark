#include "afire/audio/AmbientAudio.hpp"

#include "afire/audio/AudioListenerPose.hpp"
#include "afire/ecs/components/audio/AmbientZoneComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/volume/VolumeRegions.hpp"

namespace Afire {

namespace {

AmbientAudioMix gFrameMix{};

}  // namespace

AmbientAudioMix& GetFrameAmbientAudioMix() noexcept {
    return gFrameMix;
}

const AmbientAudioMix& GetFrameAmbientAudioMixConst() noexcept {
    return gFrameMix;
}

void ProcessAmbientZones(const GameWorld& world) noexcept {
    gFrameMix = AmbientAudioMix{};
    const AudioListenerPose& listener = GetFrameAudioListenerPoseConst();
    if (!listener.valid) {
        return;
    }

    bool found = false;
    std::int32_t bestPriority = 0;
    world.Entities().ForEachActive([&](GameObject* o) {
        if (o == nullptr) {
            return;
        }
        const AmbientZoneComponent* zone = o->GetComponent<AmbientZoneComponent>();
        if (zone == nullptr || !zone->IsEnabled()) {
            return;
        }
        if (!PointInsideVolume(listener.position, *o, zone->GetShape(), zone->GetHalfExtents())) {
            return;
        }
        if (!found || zone->GetPriority() > bestPriority) {
            found = true;
            bestPriority = zone->GetPriority();
            gFrameMix.active = true;
            gFrameMix.volumeScale = zone->GetVolumeScale();
            gFrameMix.lowPassAmount = zone->GetLowPassAmount();
        }
    });
}

}  // namespace Afire
