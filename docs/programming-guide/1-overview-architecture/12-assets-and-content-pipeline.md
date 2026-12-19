# Assets and content pipeline

Games resolve **meshes, textures, sounds, and glTF** through **`world.Assets()`** (`WorldAssets`) — registration, synchronous load, and async pump on the main thread. Built assets land under the CMake `AFIRE_BUILD_ASSETS_DIR` at build time; keys are logical strings (not always absolute paths).

See also: [Building and running](03-building-and-running.md) · [Blender glTF export](../../BLENDER_GLTF_ANIMATION_EXPORT.md) · external [Materials and lighting](../../MATERIALS_AND_LIGHTING.md).

## Path roots

| Mechanism | Use |
|-----------|-----|
| `AFIRE_BUILD_ASSETS_DIR` | Runtime root for bundled `assets/` |
| Relative keys | `"sprites/foo.png"`, `"assets/models/Fox.glb"` in registrars |
| `Utf8String(AFIRE_BUILD_ASSETS_DIR).AppendUtf8(...)` | C++ absolute fallback |

### C++

```cpp
#include "afire/config.hpp"
Utf8String path = Utf8String(AFIRE_BUILD_ASSETS_DIR).AppendUtf8("/sprites/hero.png");
```

### C\#

```csharp
// AfireScriptHost resolves asset roots from native bootstrap; use keys under assets/.
world.Assets.RegisterTextureFromFile("game/hero", "assets/sprites/hero.png");
```

### Python

```python
# Keys like "sprites/foo.png" resolve relative to engine asset dir when registered.
world.register_checkerboard_texture("game/tiles", c0, c1)
```

## Concept: procedural fallbacks (demos)

When files are missing, demos often call `Texture2D::CreateCheckerboard`, `Mesh::CreateUnitCube`, or `ProceduralSoundPresets` — keep shipping paths and keys aligned before stripping procedural code.

For **AI/agent-authored** meshes (ForgeLang → `.glb`), see [AfireForge](15-afireforge.md) and [`docs/forge/forge-lang.md`](../../forge/forge-lang.md).

## Concept: mesh registration and lifetime

### C++

```cpp
SharedPtr<Mesh> cube = MakeShared<Mesh>(Mesh::CreateUnitCube());
world.Assets().RegisterMesh(cube, "fps/unit_cube");

go->AddComponent<MeshComponent>(cube, SceneMeshSlot::Custom, albedoTint);

// Ref-counted cache pin (RAII). Dropping the handle releases one retain; may evict.
AssetHandle held = world.Assets().AcquireMesh("fps/unit_cube");
world.Assets().ReleaseMesh("fps/unit_cube");  // also available for explicit unpin
```

### C\#

```csharp
world.Assets.RegisterMesh(Mesh.CreateUnitCube(), "fps/unit_cube");
go.AddMesh(SceneMeshSlot.Custom, albedo, "fps/unit_cube");
```

### Python

```python
world.register_unit_cube_mesh("fps/unit_cube")
```

## Concept: glTF async load (priority + cancel)

### C++

```cpp
AssetLoadRequest req{};
req.path = "assets/models/Fox.glb";
req.kind = AssetLoadJobKind::Gltf;
req.priority = AssetLoadPriority::High;
req.callback = AssetLoadCallback{OnFoxReady, userData};
world.Assets().RequestLoad(req);
// world.Assets().CancelLoad(req.path, req.kind);  // if still Queued

void OnUpdate(const FrameTiming& timing, IEngineContext& ctx) override {
    world.Assets().Pump();
    if (world.Assets().IsGltfReady("assets/models/Fox.glb")) {
        SkinnedGltfAsset fox = world.Assets().LoadSkinnedGltf("assets/models/Fox.glb");
        // attach SkinnedMeshComponent + AnimatorComponent once
    }
    Game::OnUpdate(timing, ctx);
}
```

`RequestGltf` / `OnGltfReady` remain as convenience wrappers around the same queue.

Always **pump** on the main thread while loads are in flight (`ThreeDDemo`, `CharacterCameraDemo`, **#21**).

## Concept: region streaming (OPEN_WORLD A1 / B3)

`IAssetStreamer` / `RegionAssetStreamer` load and unload **asset manifests per world region** on top of `AssetHandle` (no second cache).

```cpp
#include "afire/scene/assets/streaming/RegionAssetStreamer.hpp"

RegionAssetStreamer streamer{world};

WorldRegionDescriptor hub{};
hub.id = 1;
hub.name = Utf8String("hub");
hub.bounds = AxisAlignedBox::FromMinMax({-64, -8, -64}, {64, 32, 64});
RegionAssetEntry entry{};
entry.path = Utf8String("assets/models/HubProp.glb");
entry.kind = CachedAssetKind::Gltf;
entry.priority = AssetLoadPriority::High;
hub.assets.PushBack(MoveTemp(entry));

streamer.RegisterRegion(hub);
streamer.LoadRegion(1);
while (!streamer.IsRegionReady(1) && streamer.GetRegionState(1) != RegionStreamingState::Failed) {
    streamer.Pump();  // also pumps WorldAssets
}
// ... gameplay ...
streamer.UnloadRegion(1);  // CancelLoad for in-flight jobs + AssetHandle::Reset (CPU eviction when retain hits 0)
```

Descriptors also support `dependsOn` (must be Ready first) and `preloadHints` (start loading neighbor regions). Bounds queries: `RegionContainsPoint` / `CollectRegionsContaining`.

### C\#

```csharp
const string foxPath = "assets/models/Fox.glb";
World.Assets.Pump();
while (!World.Assets.IsGltfReady(foxPath))
    World.Assets.Pump();
var fox = World.Assets.LoadSkinnedGltf(foxPath);
```

> C# does not mirror `RequestGltf` yet — kick loads with `Assets.LoadGltf` / `LoadSkinnedGltf`, then **`Assets.Pump`** until `IsGltfReady` (see [afire-sharp `C_SHARP_API.md`](https://github.com/hoihky/AfireGame-sharp/blob/main/docs/C_SHARP_API.md)).

### Python

```python
# glTF pump/bindings partial — use C++ host or extend catalog when adding gameplay.
```

## Concept: textures and audio

| Asset | Typical API |
|-------|-------------|
| 2D texture | C++: `world.Assets().RegisterTexture` / `LoadTexture` · C#: `world.Assets.RegisterTextureFromFile` |
| Sound | `SoundClip::TryLoadFromBundledAsset` — [Clips](../6-sound/02-clips.md) |
| `.afirevfx` | `VfxPlayerComponent` — [VFX](../3-3d-graphics/08-vfx-and-afirevfx.md) |

## Shipping checklist

- [ ] Copy or install `assets/` next to the executable (CMake install rules / `AFIRE_BUILD_ASSETS_DIR`).  
- [ ] Register meshes/textures in `OnAttach` before entities reference keys.  
- [ ] Pump (`Assets().Pump` / `Assets.Pump`) until `IsGltfReady` before attaching skinned meshes.  
- [ ] Verify Release build paths (no debug-only relative `../` assumptions).  
- [ ] Regenerate C\# mirrors if you add catalog methods ([Scripting](13-scripting-and-bindings.md)).

Next: [Scripting and bindings](13-scripting-and-bindings.md).
