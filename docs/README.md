# Afire documentation index

**Privacy / paths:** [PATHS_AND_PRIVACY.md](PATHS_AND_PRIVACY.md) — run `./tools/check-paths-privacy.sh` before push.

**Build / preview HTML:** from repo root run `python3 docs/site/build-docs.py` and `python3 docs/programming-guide/rebuild-site.py` (optional: `python3 docs/ensure-html-theme.py` to inline CSS). Then `cd docs && python3 -m http.server 8080` and open `http://127.0.0.1:8080/index.html`.

| Document | Audience | Summary |
|----------|----------|---------|
| [**../README.md**](../README.md) | Everyone | Quick start, build targets, repo map |
| [**programming-guide/**](programming-guide/index.md) | Game devs | Multi-part tutorial (tilemaps, TMX import, gameplay grid, pathfinding, **2D platformer components**), [**Gameplay kit**](programming-guide/1-overview-architecture/09-gameplay-kit.md), [**UI toolkits**](programming-guide/1-overview-architecture/08-ui-and-toolkits.md), [**component reference**](programming-guide/1-overview-architecture/07-game-component-reference.md) (~141 built-in kinds / 142 enum values incl. `Unknown`) |
| [**GLTF_DISPLAY_ROADMAP.md**](GLTF_DISPLAY_ROADMAP.md) | Rendering / assets | glTF display compatibility phases and test matrix |
| [**ARCHITECTURE_AND_DEVELOPER_GUIDE.md**](ARCHITECTURE_AND_DEVELOPER_GUIDE.md) | Engine & gameplay devs | Loop, ECS, rendering, feature catalog |
| [**SCENE_AND_RENDERING_GAPS.md**](SCENE_AND_RENDERING_GAPS.md) | Gameplay devs | C++ public API gaps — scene, ECS, rendering (`include/afire/`) |
| [**LIT_RENDER_API.md**](LIT_RENDER_API.md) | Game + tools devs | **Blessed** `world.Rendering().SubmitLit*` contract |
| [**SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md**](SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md) | Engine devs | Submit pipeline + spatial tree factoring; C# sync pointers |
| [**CSHARP_SCENE_SUBMIT_SYNC.md**](CSHARP_SCENE_SUBMIT_SYNC.md) | Scripting | C# surface for lit submit after native refactor |
| [**MODULE_LAYOUT.md**](MODULE_LAYOUT.md) | Engine devs | Include path moves (`memory` → `core`, `scene/submit`, …) |
| [**API_POLISH.md**](API_POLISH.md) | API design | Facades / legacy aliases tracker |
| [**CLION.md**](CLION.md) | IDE users | CMake presets, editor-debug profile |
| [**AFIRE_EDITOR_PLAN.md**](AFIRE_EDITOR_PLAN.md) | Editor contributors | Godot-style editor milestones M0–M6; scene save/load, `project.afire`, glTF prefab overrides |
| [**VFX_ROADMAP.md**](VFX_ROADMAP.md) | VFX / gameplay | Particle system phases P1–P5, built-in effects, `VfxLibrary` |
| [**GUI_EDITOR_ROADMAP.md**](GUI_EDITOR_ROADMAP.md) | UI / tools devs | `afire/ui` control inventory, editor UX tasks |
| [**LIGHTING_AND_SHADOWS.md**](LIGHTING_AND_SHADOWS.md) | Rendering | CSM, punctual lights, SSAO, frame order |
| [**MATERIALS_AND_LIGHTING.md**](MATERIALS_AND_LIGHTING.md) | Artists / rendering | PBR channels, IBL, material limits |
| [**ANIMATION_3D_ROADMAP.md**](ANIMATION_3D_ROADMAP.md) | Animation | Skeletal animation milestones |
| [**WATER_ROADMAP.md**](WATER_ROADMAP.md) | Rendering / gameplay | Water surfaces, waves, buoyancy, underwater |
| [**FOLIAGE_ROADMAP.md**](FOLIAGE_ROADMAP.md) | Rendering / world | Grass, trees, wind, instancing, LOD |
| [**ANIMATION_SAMPLE_ASSETS.md**](ANIMATION_SAMPLE_ASSETS.md) | Animation | Fox / CesiumMan clip tables, FSM resolve, test matrix |
| [**BLENDER_GLTF_ANIMATION_EXPORT.md**](BLENDER_GLTF_ANIMATION_EXPORT.md) | Artists | Blender export checklist for skinned glTF |
| [**AFIRE_SHARP.md**](AFIRE_SHARP.md) | Scripting | Sibling **afire-sharp** repo: CMake, presets, HelloCsGame debug |
| [**CSHARP_SCRIPTING.md**](CSHARP_SCRIPTING.md) | Scripting | Interop architecture, `AfireScriptHost`, managed game workflow |
| [**COMPONENT_SCRIPT_CODEGEN.md**](COMPONENT_SCRIPT_CODEGEN.md) | Scripting | Component script catalog, regen pipeline |
| [**BINDINGS_COVERAGE.md**](BINDINGS_COVERAGE.md) | Scripting | C# mirrors vs C++ components; closing gaps |
| [**OPEN_WORLD_ACTION_ROADMAP.md**](OPEN_WORLD_ACTION_ROADMAP.md) | Long-term | Streaming, rendering scale (D8–D12), physics (E5–E10), AI/nav (Phase K), combat |
| [**FPS_CAMPAIGN_ROADMAP.md**](FPS_CAMPAIGN_ROADMAP.md) | 3D gameplay | Multi-map FPS demo (**#32 / U**), level components, checkpoints |
| [**2D_ARPG_FEATURES.md**](2D_ARPG_FEATURES.md) | 2D gameplay | Physics, queries, anim FSM backlog |

**Also:** [`.run/README.md`](../.run/README.md) (CLion run configs), [`afire_editor/CLION.md`](../afire_editor/CLION.md), [`assets/CREDITS.md`](../assets/CREDITS.md).
