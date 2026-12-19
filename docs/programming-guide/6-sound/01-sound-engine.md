# Sound Engine

Audio is **software mixed** on the main thread: `Engine::Run` calls **`SoundEngine::Startup` before `OnAttach`**, then pumps `SoundEngine` after each `OnUpdate`. Entity one-shots use `SoundCueComponent`; `ProcessSoundCues` runs in `Game::OnUpdate` / `Simulation.ProcessSoundCues` (C#).

**Components:** [Sound cue](../7-game-components-usage/10-ai-audio-world.md#soundcuecomponent).

## Architecture

```mermaid
flowchart LR
    Cue[SoundCueComponent::Queue] --> Process[ProcessSoundCues]
    Process --> Mixer[SoundMixer]
    BGM[SetBackgroundMusic / TrySetBackgroundMusic] --> Mixer
    Engine[PumpFrame] --> Mixer
```

## Concept: background music

### C++

```cpp
void OnAttach(IEngineContext& context) override {
    if (SoundEngine* se = context.TryGetSoundEngine()) {
        SharedPtr<SoundClip> bgm = TryLoadSoundClipFromBundledAsset("assets/audio/time_for_adventure.mp3");
        if (bgm) se->SetBackgroundMusic(bgm, 0.32F, true);
    }
}
```

Prefer checking `se->IsRunning()` when starting BGM from code that might run before engine audio startup (shell menu demos load after Startup; ScriptHost attach runs after Startup as of current `Engine::Run`).

### C\#

There is no managed `SoundEngine` handle. Use context helpers (AfireInterop → `IEngineContext`):

```csharp
// Preferred for demos (afire-template AfireDemoFoundation.DemoAudio):
DemoAudio.TryStartAdventureBgm(context);           // time_for_adventure.mp3 then .wav
DemoAudio.TryStartBgm(context, "assets/audio/LivelyCity.wav", 0.30f);
DemoAudio.StopBgm(context);

// Or call the binding directly:
context.TrySetBackgroundMusic("assets/audio/JDSherbert-LinkCable.wav", 0.30f, loop: true);
context.ClearBackgroundMusic();
```

Paths are resolved like C++ `TryLoadSoundClipFromBundledAsset` (`AFIRE_ASSETS_DIR` / build assets / relative to `AFIRE_ENGINE_ROOT` cwd).

### Python

```python
def on_attach(self, context):
    se = context.try_get_sound_engine()
    if se is not None:
        se.set_background_music("assets/audio/time_for_adventure.wav", 0.32, loop=True)
```

## Concept: one-shot via cue component

### C++

```cpp
#include "afire/ecs/components/audio/SoundCueComponent.hpp"

player->AddComponent<SoundCueComponent>()->Queue(jumpSfx, 0.9F);
// Game::OnUpdate → ProcessSoundCues → ProcessAudioListeners → spatial pan
```

Mount `AudioListenerComponent` on camera for 3D panning.

### C\#

```csharp
player.AddSoundCue().QueueBundledClip("assets/audio/jump.wav", 0.9f);
// or: cue.QueuePreset(ProceduralSoundPreset.Jump, 0.9f);
world.ProcessSoundCues(context);   // each frame (DemoAudio.Pump)
```

### Python

```python
player.get_or_add_default_component(ComponentKind.SoundCue)
camera.get_or_add_default_component(ComponentKind.AudioListener)
```

## Procedural fallback

When WAV missing, `Platformer2DDemo` uses `SoundClip::CreateToneBlip` — [Sound Clips](02-clips.md). C# demos often use `ProceduralSoundPreset` + `QueuePreset` or bundled clips under `assets/audio/`.

## Ambient zones

`AmbientZoneComponent` scales volume and low-pass when the listener is inside the box — [Ambient zones & music](05-ambient-zones-and-mix.md).
