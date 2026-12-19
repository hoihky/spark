> **Disclaimer:** This project is an experimental, work-in-progress prototype built with the help of "vibe coding". Things will break. Features are currently missing, and the build scripts might not work at all. It is shared purely for educational or entertainment purposes.

> **Name change (19 Dec 2026):** This game engine was renamed from **Spark** to **Afire**. Sibling repos are now **afire-sharp** and **afire-template** (formerly spark-sharp / spark-template).

<p align="center">
  <img src="docs/media/afire-engine-logo.jpg" alt="Afire game engine logo" width="360" />
</p>

# Afire

Afire is a **C++23** game engine with a Vulkan forward renderer, entity–component scene model, retained-mode GUI, optional **Dear ImGui** tool UI, and an in-progress editor.

## Showcase

In-engine captures from **AfireDemo** (F12 screenshot, F9 video recording).

### Screenshots

| | | |
|:---:|:---:|:---:|
| <img src="docs/media/showcase-01.png" alt="Afire demo screenshot 1" width="400" /> | <img src="docs/media/showcase-02.png" alt="Afire demo screenshot 2" width="400" /> | <img src="docs/media/showcase-03.png" alt="Afire demo screenshot 3" width="400" /> |
| <img src="docs/media/showcase-04.png" alt="Afire demo screenshot 4" width="400" /> | <img src="docs/media/showcase-05.png" alt="Afire demo screenshot 5" width="400" /> | <img src="docs/media/showcase-06.png" alt="Afire demo screenshot 6" width="400" /> |
| <img src="docs/media/showcase-07.png" alt="Afire demo screenshot 7" width="400" /> | <img src="docs/media/showcase-08.png" alt="Afire demo screenshot 8" width="400" /> | <img src="docs/media/showcase-09.png" alt="Afire demo screenshot 9" width="400" /> |
| <img src="docs/media/showcase-10.png" alt="Afire demo screenshot 10" width="400" /> | <img src="docs/media/showcase-11.png" alt="Afire demo screenshot 11" width="400" /> | <img src="docs/media/showcase-12.png" alt="Afire demo screenshot 12" width="400" /> |
 

## Quick start

**Requirements:** CMake ≥ 3.28, C++23, [Vulkan SDK](https://vulkan.lunarg.com/) (`glslangValidator` on `PATH`), network on first configure (GLFW FetchContent, fonts, sample assets).

```bash
cmake --preset debug
cmake --build cmake-build-debug -j
./cmake-build-debug/AfireDemo
```

| Target | Path (debug preset) | Purpose |
|--------|---------------------|---------|
| **AfireDemo** | `cmake-build-debug/AfireDemo` | Interactive launcher + **33** built-in modes (`DemoCatalog.cpp`) |
| **AfireEditor** | `cmake-build-debug/afire_editor/AfireEditor` | 3D editor shell (edit mode, dock UI) |
| **AfireGameplay** | `cmake-build-debug/libAfireGameplay.a` | Optional combat / pickups / game-flow kit (`AFIRE_BUILD_GAMEPLAY=ON`) |

**C# scripting:** sibling repo [**afire-sharp**](docs/AFIRE_SHARP.md) (`AfireInterop`, `Afire.Bindings`, `AfireScriptHost`). Managed demos / ARPG template: sibling [**afire-template**](https://github.com/hoihky/AfireGame-template) `C#/`.

**Editor-only slim build:** `cmake --preset editor-debug && cmake --build cmake-build-editor --target AfireEditor`

See [`docs/CLION.md`](docs/CLION.md) and [`.run/README.md`](.run/README.md) for CLion presets and run configurations.

## Documentation

| Document | Contents |
|----------|----------|
| [**Intro site**](docs/index.html) | Portfolio-style overview — EN / [简体](docs/index.zh-Hans.html) / [繁體](docs/index.zh-Hant.html) |
| [**Programming guide**](docs/programming-guide/index.md) | Tutorials + [gameplay kit](docs/programming-guide/1-overview-architecture/09-gameplay-kit.md) + [UI toolkits](docs/programming-guide/1-overview-architecture/08-ui-and-toolkits.md) + [component reference](docs/programming-guide/1-overview-architecture/07-game-component-reference.md) |
| [**Architecture & Developer Guide**](docs/ARCHITECTURE_AND_DEVELOPER_GUIDE.md) | Engine loop, ECS, rendering data path, feature catalog |
| [**Scene & Rendering API Gaps**](docs/SCENE_AND_RENDERING_GAPS.md) | C++ public API gap analysis (`include/afire/`, scene + 3D render) |
| [**3D Action Game Gaps**](docs/3D_ACTION_GAME_GAPS.md) | Animation, materials, and scene management gaps for action games |
| [**glTF Display Roadmap**](docs/GLTF_DISPLAY_ROADMAP.md) | glTF compatibility phases and AfireDemo reference |
| [**Lighting & Shadows**](docs/LIGHTING_AND_SHADOWS.md) | CSM, punctual lights, SSAO, HDR/tonemap |
| [**Materials & Lighting**](docs/MATERIALS_AND_LIGHTING.md) | PBR channels, IBL, material limits |
| [**Afire Editor Plan**](docs/AFIRE_EDITOR_PLAN.md) | Editor milestones, project/asset workflow |
| [**C# scripting**](docs/AFIRE_SHARP.md) | Built from sibling **afire-sharp** (see also [architecture notes](docs/CSHARP_SCRIPTING.md)) |
| [**Component bindgen**](docs/COMPONENT_SCRIPT_CODEGEN.md) | `component-script-catalog.json` → C# mirrors |
| [**GUI & Editor Roadmap**](docs/GUI_EDITOR_ROADMAP.md) | GUI toolkit and authoring UI tasks |
| [**3D Animation Roadmap**](docs/ANIMATION_3D_ROADMAP.md) | Skeletal animation milestones |
| [**Open World Roadmap**](docs/OPEN_WORLD_ACTION_ROADMAP.md) | Long-horizon streaming/combat/AI plan |
| [**2D ARPG Features**](docs/2D_ARPG_FEATURES.md) | 2D gameplay backlog |

## Repository layout

```
include/afire/     Public API (engine, ecs, scene, render, gameplay, gui, imgui, editor, …)
src/afire/         Implementations
src/Engine.cpp     Engine loop (not under src/afire/engine/)
assets/            Runtime fonts, models, textures
shaders/           GLSL → SPIR-V (AfireShaders target)
docs/              Design docs and roadmaps
cmake/             AfireEngine, AfireGameplay, tests, shaders
afire_editor/      AfireEditor executable
```

**C# bindings:** [`docs/AFIRE_SHARP.md`](docs/AFIRE_SHARP.md). Regenerate from **afire-sharp** (`tools/generate-csharp-bindings.sh`). Script API surface is declared in **afire-sharp** `component-script-catalog.json`.

**Render headers** live under `include/afire/render/` in stage subfolders (not flat `render/*.hpp`):

| Subfolder | Examples |
|-----------|----------|
| `platform/` | `Window.hpp` |
| `core/` | `VulkanRenderer.hpp`, `VulkanDeviceContext.hpp`, `VulkanFrameSync.hpp`, `VulkanFrameCapture.hpp` |
| `gpu/` | `VulkanGpuBufferImage.hpp`, `VulkanSpvShaderLoader.hpp` |
| `present/` | `VulkanPresentRenderPass.hpp`, `VulkanPresentationFramebuffers.hpp`, `VulkanDepthResources.hpp` |
| `scene/` | `VulkanScenePipeline.hpp`, `VulkanSceneDescriptors.hpp`, `VulkanSceneOpaquePass.hpp` |
| `shadow/` | `VulkanDirectionalShadowPass.hpp`, `VulkanPunctualShadowPass.hpp` |
| `post/` | `VulkanHdrTonemapPass.hpp`, `VulkanScreenSpaceEffectsPass.hpp` |
| `sprites2d/` | `VulkanSpritePass.hpp`, `VulkanTilemapPass.hpp`, `VulkanParticlePass.hpp` |
| `ui/` | `VulkanScreenUiPass.hpp` |
| `capture/` | `VulkanScreenshotCapture.hpp`, `VulkanVideoCapture.hpp` |
| `lighting/` | `SceneLightingResolver.hpp`, `SceneLightingProfile.hpp` |
| `foliage/` | Foliage / grass GPU paths |

## Mental model

1. **Simulation** — `GameWorld` + `GameObject` + `GameComponent`; tick via `IGame::OnUpdate`.
2. **Render snapshot** — Each frame, gameplay fills `SceneRenderParams` (draws, lights, sprites, UI).
3. **Presentation** — `VulkanRenderer` orchestrates passes under `render/*/` (shadow → HDR scene → SSAO → tonemap → screen UI). Instance/device/swapchain live in `VulkanDeviceContext`; frame sync in `VulkanFrameSync`.

Games implement `IGame` (`afire/engine/IGame.hpp`). Optional `Game` base owns a `Scene` and forwards component updates.

## License

Afire is licensed under the [MIT License](LICENSE) with the [Commons Clause](https://commonsclause.com) restriction, which prohibits selling the software itself.

## Asset credits

See [`assets/CREDITS.md`](assets/CREDITS.md).
