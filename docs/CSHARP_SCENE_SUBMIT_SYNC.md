# C# sync: scene submit & spatial (engine refactor)

Companion repo: **[afire-sharp](../AFIRE_SHARP.md)**. Engine-side factoring log: **[SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md](SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md)**. Regenerate ClangSharp bindings after editing `AfireInterop.h` / `AfireInteropTypes.h`.

**Privacy:** use `AFIRE_ENGINE_ROOT=/path/to/afire` in examples; run `./tools/check-paths-privacy.sh` in each repo before push ([PATHS_AND_PRIVACY.md](PATHS_AND_PRIVACY.md)).

## C++ changes consolidated

| Area | C++ layout | Behavior |
|------|------------|----------|
| **Spatial indexes** | `afire/scene/spatial/` | `BvhTree`, `OctTree`, `QuadTree` — used from `SceneSpatialCull` |
| **Lit pipeline** | `LitSceneSubmitter` | Replaces monolithic `SceneSubmit.cpp` fill path |
| **Mesh collect** | `SceneMeshSubmitCollectors` | Rigid + skinned frustum sinks |
| **Sort / partition** | `SceneDrawListSorter` | Opaque/transparent partition, sprite/tilemap/water order |
| **Domains** | `SceneWaterSubmit`, `SceneTilemapSubmit` | Still native-only inside fill |
| **Public entry** | `WorldRendering.hpp` | `world.Rendering().SubmitLit*`; legacy `SceneSubmit.hpp` |
| **Options** | `LitSceneSubmitOptions` | `sceneForCulling` enables spatial frustum when `Scene` is set |

## C# surface (afire-sharp)

| C++ | C# |
|-----|-----|
| `LitSceneSubmitOptions` | `LitSceneSubmitOptions` + `AfireLitSceneSubmitOptions` (blittable) |
| `world.Rendering().SubmitLit` | `world.Rendering.SubmitLit` |
| `world.Rendering().FillLit(..., options)` | `world.Rendering.FillLit` / `FillStandardLitSceneParams(..., options)` |
| `world.Rendering().SubmitLitWithCamera` | `world.Rendering.SubmitLitWithCamera` |
| `TryFillSceneCameraFromWorld` | `LitScene.TryResolveCamera` / `afire_scene_try_resolve_lit_camera` |
| `ScenePartitionKind` | `ScenePartitionKind` + `SceneSpatialPolicyComponent.Partition` |
| `LitSceneSubmitter`, `SceneDrawListSorter`, spatial trees | **Not** script API (run inside native fill) |

### Frustum culling from C#

Set `LitSceneSubmitOptions.UseSceneFrustumCulling = true` before fill/submit. Native code passes `IEngineContext::TryGetScene()` as `sceneForCulling`. Tune acceleration via `SceneSpatialPolicyComponent.Partition` (`Octree` → engine `OctTree`).

### Deprecated

- Prefer **`world.Rendering.SubmitLit*`** — see engine [LIT_RENDER_API.md](LIT_RENDER_API.md).
- `LitScene.Builder`, `SceneSubmit.*`, `SubmitStandardLit*` names remain for compatibility.

## New interop symbols

- `afire_scene_fill_standard_lit_from_world_options`
- `afire_scene_submit_standard_lit_from_world_options`
- `afire_scene_try_resolve_lit_camera`
- `afire_scene_submit_standard_lit_with_camera`
- `AfireScenePartitionKind` / `AfireLitSceneSubmitOptions` in `AfireInteropTypes.h`

See **afire-sharp** `docs/C_SHARP_API.md` for usage examples.

### C# bindings quirks

- **`Vector3`** is a readonly struct in generated bindings — use object initializers (`new Vector3 { X = …, Y = …, Z = … }`), not `new Vector3(x, y, z)`.
- **`FromNative`** on blittable structs: pass by value in hand-written wrappers (generated P/Invoke may not accept `in` on argument 1).

*Last updated: 2026-11.*