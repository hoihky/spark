#include "afire/audio/SoundSubsystem.hpp"

#include "afire/audio/AmbientAudio.hpp"
#include "afire/audio/AudioSpatial.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/ecs/components/audio/SoundCueComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace Afire {

void SoundSubsystem::UpdateListeners(const GameWorld& world) noexcept {
    ProcessAudioListeners(world);
}

void SoundSubsystem::UpdateAmbient(const GameWorld& world) noexcept {
    ProcessAmbientZones(world);
}

void SoundSubsystem::DrainSoundCues(GameWorld& world, IEngineContext& context) {
    SoundEngine* audio = context.TryGetSoundEngine();
    if (audio == nullptr || !audio->IsRunning()) {
        return;
    }
    world.Entities().ForEachComponent<SoundCueComponent>([audio](GameObject* /*owner*/, SoundCueComponent& cue) {
        cue.FlushTo(audio);
    });
}

void SoundSubsystem::ProcessFrame(GameWorld& world, IEngineContext& context) {
    UpdateListeners(world);
    UpdateAmbient(world);
    DrainSoundCues(world, context);
}

void ProcessSoundCues(GameWorld& world, IEngineContext& context) {
    SoundSubsystem::ProcessFrame(world, context);
}

}  // namespace Afire
