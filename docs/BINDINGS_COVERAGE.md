# C# bindings coverage (vs C++ components)

Interop and generated **`Afire.Bindings`** live in the sibling **[afire-sharp](AFIRE_SHARP.md)** repo. Scriptable surface is declared in **afire-sharp** `component-script-catalog.json` and exported through a stable C ABI (`AfireInterop`).

## Regenerate and audit

Use a placeholder engine path (see [PATHS_AND_PRIVACY.md](PATHS_AND_PRIVACY.md)); do not commit machine-specific paths.

```bash
export AFIRE_ENGINE_ROOT=/path/to/afire
cd /path/to/afire-sharp
./tools/generate-csharp-bindings.sh
python3 tools/scan-cpp-component-api.py
# Report: scripting/bindings/binding-coverage.json
```

**Audit caveat:** `kindsWithoutInteropPrefix` in that JSON is produced by `scan-cpp-component-api.py`, which guesses `afire_<prefix>_` from the component class name (`PascalCase` → `snake_case`). It does **not** read `component-script-catalog.json` prefixes. Expect **false negatives** when the catalog uses an abbreviated or alternate prefix, for example:

| `ComponentKind` | Scanner expects | Catalog / interop prefix |
|-----------------|-----------------|---------------------------|
| `AnimationEventReceiver` | `animation_event_receiver` | `anim_event_receiver` (+ manual mirror codegen) |
| `ParallaxLayer` | `parallax_layer` | `parallax` |
| `Character3DAnimFsm` | `character3_d_anim_fsm` | `char_3d_fsm` |
| `Character3DBody` | `character3_d_body` | `character_3d_body` |
| `Rigidbody3D` | `rigidbody3_d` | `rigidbody_3d` |

Treat **`component-script-catalog.json` + generated `afire_*` symbols** as source of truth for script surface; use the scanner report only as a coarse header scan.

After a full regen, expect **~1,000+** `afire_*` exports and **~120+** `Components/FromInterop/*.g.cs` mirrors (plus handle-only types under `Components/Generated/`). Keep `AfireInteropComponentKinds.h` aligned with C++ `ComponentKind` (**142** values incl. `Unknown`).

## What is exposed

| Layer | C# access |
|-------|-----------|
| All `ComponentKind` values in `Ecs.hpp` | `GameObject.GetOrAdd*` / `TryGet*` (see `GameObject.ComponentAccess.g.cs`) |
| Methods listed in `component-script-catalog.json` | `Components/FromInterop/*Component.g.cs` properties and methods |
| Manual `AfireInterop.h` | `Native.g.cs` + `CppMirrors.g.cs` (`Game`, `GameWorld`, `AddTerrain`, animator, mesh-by-key, …) |

## Intentionally not mirrored (C++-only today)

These patterns are skipped by bindgen (`validate_component_script_catalog.py` / `afire_script_bindgen.py`):

| Pattern | Examples | Workaround in C# |
|---------|----------|------------------|
| `Function<>` / `std::function` callbacks | `PhysicsContactListener3DComponent::SetContactHandler`, `GameplayInventoryCollectorComponent::SetOnItemReceived`, `PickupComponent::SetOnCollected` | Use **`SignalId`** (`Physics3DContact`, `ItemCollected`) or auto-collect pickups + trigger volumes |
| Methods taking `GameObject& owner` | `Hurtbox3DComponent::GetWorldCenter(owner)` | Pass owner from your `GameObject` handle; use world-space helpers on related components |
| `SharedPtr<>` / asset constructors | `Mesh`, `Animator`, `Terrain`, … | `afire_object_add_*` / `GameObject.Add*` in **`CppMirrors.g.cs`** |
| Internal engine hooks | `FoliageInstancedMeshComponent::RebuildInstanceCache` | C++ editor / systems only |
| Full `Transform` struct | `GetLocalTransform()` | Use existing `afire_transform_set_translation` / rotation / scale in **`AfireInterop.h`** |
| String getters (`const char*`) | `PickupComponent::GetItemId` | Setters bind; read via game state / signals if needed |

**Manual world interop (non-catalog):** `afire_world_run_gameplay_slice`, `afire_world_gameplay_interact_press`, `afire_world_process_grid_nav_2d` — C# `world.Gameplay` / `Simulation.RunGameplaySlice` / `ProcessGridNav2D`. Reference sample: **afire-sharp** `scripting/samples/PlatformerCsGame`.

Non-component engine APIs (Vulkan, editor, AfireForge, raw physics world, save ABI) remain C++-only unless added manually to **`AfireInterop.h`**.

**Scene submit / spatial (2026):** C++ refactor (`LitSceneSubmitter`, `afire/scene/spatial`, `SceneDrawListSorter`) stays native-internal. Script surface: `LitSceneSubmitOptions`, `LitScene.Builder`, camera resolve, frustum flag — see **[CSHARP_SCENE_SUBMIT_SYNC.md](CSHARP_SCENE_SUBMIT_SYNC.md)** and **[SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md](SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md)**.

## Closing a gap

1. Add `{ "suffix", "member" }` to **`component-script-catalog.json`** in **afire-sharp** and implement the C++ member in **`include/afire/ecs/components/...`** (this repo).
2. Run **`./tools/generate-csharp-bindings.sh`** in **afire-sharp**.
3. If the component needs constructor args, add `afire_object_add_*` in **`AfireInterop.h`** and mirror in **`CppMirrors.g.cs`**; add kind to `FACTORY_DENY` if needed.

See **[COMPONENT_SCRIPT_CODEGEN.md](COMPONENT_SCRIPT_CODEGEN.md)** for the full pipeline.
