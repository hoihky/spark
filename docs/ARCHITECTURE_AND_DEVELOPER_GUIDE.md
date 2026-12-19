# Spark — Architecture & Developer Guide

This document describes how the **Spark** game engine is organized and how to build games on top of its C++ API. It is aimed at engine contributors and gameplay programmers reading the repository.

---

## 1. What Spark Is

Spark is a **C++23** codebase that provides:

- A **window + input** layer (GLFW).
- A **Vulkan** renderer (`VulkanRenderer` implements `IFramePresenter`).
- An **entity–component** style scene (`GameWorld`, `GameObject`, `GameComponent`).
- **Forward-lit 3D** with directional + optional **shadow map**, **point** and **spot** lights, **PBR** and **toon** shading, optional **normal** and **ORM** texture maps on draws.
- **Optional** 2D and **3D** toy physics (`PhysicsSubsystem`, `PhysicsWorld2D`, `PhysicsWorld3D`).
- A **retained-mode UI** (`UiCanvasComponent`, controls under `spark/ui/`).
- Optional **Dear ImGui** tool UI (`spark/ui/imgui/`, `SPARK_ENABLE_IMGUI`, docking branch) alongside the retained stack.
- **Asset loading** (meshes, glTF, textures, fonts, skinned characters) with caching on `WorldAssets` (`world.Assets()`) backed by `GameWorldAssetCache`.

The default executable (`src/main.cpp`) constructs `Engine` with **`NewShellDemoGame()`** (`spark/demo/NewShellDemoGame.hpp`) — the interactive launcher plus **33** built-in modes (32 shell demos + optional SparkEditor when `SPARK_HAS_EDITOR`). Catalog: **`DemoCatalog`** (`include/spark/demo/DemoCatalog.hpp`) and the programming guide [SparkDemo catalog](programming-guide/1-overview-architecture/10-sparkdemo-catalog.md). Recommended demos are marked with `*` in the menu.

---

## 2. Repository Layout (Mental Map)

| Area | Role |
|------|------|
| `include/spark/` | Public headers: engine, ECS, scene, math, render, physics, GUI, demos. |
| `src/spark/` | Implementations matching the above. |
| `src/main.cpp` | Entry: `Engine` + concrete `IGame`. |
| `assets/` | Fonts, models, textures used by demos. |
| `docs/` | Supplementary design notes — e.g. [`LIGHTING_AND_SHADOWS.md`](LIGHTING_AND_SHADOWS.md), [`MATERIALS_AND_LIGHTING.md`](MATERIALS_AND_LIGHTING.md), [`SCENE_AND_RENDERING_GAPS.md`](SCENE_AND_RENDERING_GAPS.md), [`2D_ARPG_FEATURES.md`](2D_ARPG_FEATURES.md), [`OPEN_WORLD_ACTION_ROADMAP.md`](OPEN_WORLD_ACTION_ROADMAP.md). |
| `CMakeLists.txt` | Project, dependencies (e.g. GLFW via FetchContent), targets. |

Key header groups:

- **Engine loop:** `spark/engine/` — `Engine`, `IGame`, `Game`, `ISceneProvider`, `IEngineContext`, `EngineContext`, `GlfwInput`, `FrameTiming`, `SceneRenderParams`.
- **World & entities:** `spark/scene/core/GameWorld.hpp`, `spark/ecs/GameObject.hpp`, `spark/scene/core/Scene.hpp`.
- **Components:** `spark/ecs/components/` — domain subfolders (`core/`, `rendering/`, `lighting/`, `camera/`, `physics/2d|3d/`, `animation/`, `ai/`, `audio/`, `ui/`, `world/`).
- **Math & containers:** `spark/math/`, `spark/core/`, `spark/core/` (`SharedPtr`, `UniquePtr`, `Array`, `Utf8String`, `Optional`, `Function`, `HashMap`, `Queue`).
- **Rendering contract:** `spark/engine/SceneRenderParams.hpp` — what the GPU path consumes each frame.
- **Fast path for lit scenes:** `world.Rendering().SubmitLit*` (`WorldRendering.hpp` → `LitSceneSubmitter`, …). Legacy: `SceneSubmit.hpp`. See [LIT_RENDER_API.md](LIT_RENDER_API.md) and `include/spark/scene/submit/README.md`.

---

## 3. Build & Run (C++)

- **CMake** ≥ 3.28, **C++23**, **Vulkan SDK** (`glslangValidator` on `PATH`).
- Dependencies are pulled by CMake (e.g. **GLFW 3.4**); UI fonts and sample assets may download on first configure (see root `CMakeLists.txt`).
- **Presets** ([`CMakePresets.json`](../CMakePresets.json)):

| Preset | Build dir | Targets |
|--------|-----------|---------|
| `debug` | `cmake-build-debug/` | SparkDemo, SparkEditor (`SPARK_BUILD_GAMEPLAY=ON`) |
| `editor-debug` | `cmake-build-editor/` | SparkEditor only (shared `SparkEngine`, no demos in engine lib) |

```bash
cmake --preset debug
cmake --build cmake-build-debug -j
./cmake-build-debug/SparkDemo
./cmake-build-debug/spark_editor/SparkEditor
```

See [`README.md`](../README.md), [`docs/CLION.md`](CLION.md), and [`.run/README.md`](../.run/README.md) for CLion profiles and run configs.

External games: link against `SparkEngine` from your own CMake target (see programming guide [Building and Running](programming-guide/1-overview-architecture/03-building-and-running.md)). Copy patterns from `src/spark/demo/` — `Platformer2DDemo` for 2D, `CharacterCameraDemo` for 3D.

---

## 4. High-Level Architecture

```mermaid
flowchart TB
    subgraph app [Application]
        IGame["IGame implementation"]
    end
    subgraph engine [Engine]
        Loop["Main loop — poll, tick, render, present"]
        Ctx[IEngineContext]
    end
    subgraph world [Simulation]
        GW[GameWorld]
        GO["GameObjects and Components"]
    end
    subgraph draw [Frame output]
        SRP[SceneRenderParams]
        VK["VulkanRenderer / IFramePresenter"]
    end
    IGame --> Loop
    Loop --> Ctx
    IGame --> GW
    GW --> GO
    IGame --> SRP
    Ctx --> VK
    SRP --> VK
```

**Design idea:** game code depends on **small interfaces** (`IGame`, `IEngineContext`, `IFramePresenter`) and on **data** (`SceneRenderParams`), not on the concrete Vulkan implementation inside `Engine`.

### 4.1 Class relationships (engine layer)

The runtime object graph is intentionally shallow: **`Engine`** owns the window, the concrete **`VulkanRenderer`** (as `IFramePresenter`), input, an **`IEngineContext`** implementation, and your **`IGame`**. Simulation state lives under **`GameWorld`**; rendering is a **pure data hand-off** via **`SceneRenderParams`** each frame.

```mermaid
classDiagram
    class Engine
    class IGame
    class Game
    class Scene
    class GameWorld
    class GameObject
    class GameComponent
    class IEngineContext
    class IFramePresenter
    class VulkanRenderer
    Engine o-- IGame
    Engine o-- IEngineContext
    Engine o-- IFramePresenter
    VulkanRenderer ..|> IFramePresenter
    IEngineContext ..> IFramePresenter
    Game --|> IGame
    Game *-- Scene
    Scene *-- GameWorld
    GameWorld o-- GameObject
    GameObject o-- GameComponent
    Engine : +Run()
    IGame : +OnAttach()
    IGame : +OnUpdate()
    IGame : +OnRender()
    IGame : +OnDetach()
    Game : +GetWorld()
    Scene : +GetWorld()
    Scene : +ForEachDrawable()
    GameWorld : +CreateGameObject()
    GameWorld : +UpdateGameObjects()
    GameObject : +AddComponent()
    GameObject : +GetComponent()
    GameComponent : +OnUpdate()
    IEngineContext : +GetInput()
    IEngineContext : +SetSceneRenderParams()
    IFramePresenter : +PresentFrame()
    IFramePresenter : +SetSceneRenderParams()
    VulkanRenderer : +DrawFrame()
```

**How to read this diagram**

- **`IGame`** is the only polymorphic “application” type the engine loop calls; **`Game`** is an optional base that owns **`Scene`**, implements **`ISceneProvider`**, and forwards **`OnUpdate`** to **`GameWorld::UpdateGameObjects`**.
- **`Scene`** does not own entities; it is a **query façade** over the same **`GameWorld`** (iterators for drawables, lights, GUI roots, etc.).
- **`IEngineContext`** is the stable façade for gameplay; the default implementation is **`EngineContext`**; input is **`GlfwInput`**. **`SetSceneRenderParams`** ultimately reaches **`VulkanRenderer`** without game code including Vulkan headers.
- **`GameObject` ↔ `GameComponent`**: one object holds a **set** of components (typically one instance per concrete `ComponentKind`); components receive **`OnUpdate`** when the world ticks.

---

## 5. Engine feature catalog (by subsystem)

This section is a **feature-oriented index**: what exists in the tree today, which headers to open first, and how features connect. Deeper lighting notes live in [`docs/LIGHTING_AND_SHADOWS.md`](LIGHTING_AND_SHADOWS.md); ARPG-oriented 2D notes in [`docs/2D_ARPG_FEATURES.md`](2D_ARPG_FEATURES.md).

### 5.1 Application shell and frame loop

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Engine entry** | Owns window, presenter, input, runs the loop | `spark/engine/Engine.hpp`, `src/Engine.cpp` |
| **Game contract** | Your simulation + render hooks | `IGame` (`spark/engine/IGame.hpp`), optional `Game` base (`spark/engine/Game.hpp`) |
| **Per-frame timing** | Delta time, wall time, frame counter | `FrameTiming` (`spark/engine/FrameTiming.hpp`) |
| **Engine façade to gameplay** | Input, framebuffer size, scene params hand-off, optional ImGui layer | `IEngineContext` / `EngineContext`; `TryGetImGuiLayer()`; input via `GlfwInput` |
| **Presentation abstraction** | Swapchain / GPU without leaking into `IGame` | `IFramePresenter` (`spark/engine/IFramePresenter.hpp`), default impl `VulkanRenderer` |
| **Shell / demos** | Launcher and built-in modes | `NewShellDemoGame`, `DemoCatalog`, `DemoHelpHud`, modes under `include/spark/demo/` |

### 5.2 World, entities, and scene queries

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Entity storage** | Create/destroy objects, hierarchy, tick components | `GameWorld` (`spark/scene/core/GameWorld.hpp`) |
| **Entity** | Named node + component bag + world matrix | `GameObject` (`spark/ecs/GameObject.hpp`) |
| **Local transform** | TRS; parent chain → `GetWorldMatrix` | `TransformComponent` |
| **Render-side queries** | Iterate drawables, lights, UI roots without owning entities | `Scene` (`spark/scene/core/Scene.hpp`) — `ForEachDrawable`, `ForEachSkinnedDrawable`, `ForEachPointLight`, `ForEachSpotLight`, `ForEachSky`, `ForEachTextOverlay`, `ForEachParticleEmitter`, `ForEachUiCanvas` |
| **Optional culling** | Frustum-limited variants + partition policy | `SetSpatialPartitionKind`, `ForEachDrawableInViewFrustum`, `SceneSpatialPolicyComponent`, `ScenePartitionKind` |
| **Sibling messaging** | Decouple components on the same object | `EmitSignal` / `OnSignal` (`spark/ecs/Signal.hpp`) |

### 5.3 Forward 3D rendering (data path)

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Frame GPU snapshot** | Immutable description of one frame’s draws, lights, UI | `SceneRenderParams` (`spark/engine/SceneRenderParams.hpp`) |
| **Built-in mesh buckets** | Packed unit cube / ground in GPU VB/IB | `SceneMeshSlot` (`UnitCube`, `GroundPlane`, `Custom`) |
| **Per-object draw** | Model matrix, albedo, textures, PBR scalars, toon params, skin palette | `SceneDrawItem` — `textureLayer`, `normalMapLayer`, `metallicRoughnessMapLayer` index `sceneTextures`; optional `customMesh` / `skinnedMesh` + `jointPalette` |
| **Texture array** | Up to **16** RGBA8 layers bound as one array texture | `sceneTextures`, `MaxSceneTextures`; uploads in `VulkanRenderer::RecordSceneTextureUploads` |
| **HDR texture array** | Up to **8** linear float (equirect / `.hdr`) layers for skies and IBL | `sceneHdrTextures`, `MaxSceneHdrTextures`; `VulkanSceneHdrTextureUploader`; `SceneDrawItem::textureIsHdr` |
| **World clear color** | Optional solid-color HDR scene background (no sky mesh) | `worldClearColorEnabled`, `worldClearColor` on `SceneRenderParams` |
| **Directional “sun”** | Key light direction + color + intensity on params | `lightDirectionWorld`, `lightColor`, `lightIntensity` |
| **Hemisphere / flat ambient** | Fill lighting | `ambientColor` |
| **Directional shadows** | CSM atlas + PCF in `scene.frag` | `directionalShadowsEnabled`, `shadowBias`, `shadowNormalBias`, `shadowDepthSampleFlipV` — details in [`LIGHTING_AND_SHADOWS.md`](LIGHTING_AND_SHADOWS.md) |
| **Punctual shadows** | Spot atlas + point depth array | `punctualShadowsEnabled`; `castsShadow` on point/spot lights — see [`LIGHTING_AND_SHADOWS.md`](LIGHTING_AND_SHADOWS.md) |
| **Point lights** | Omnidirectional; ECS → `pointLights`; **256** max on GPU | `ScenePointLight`, `PointLightComponent`, `MaxPointLights` |
| **Spot lights** | Cone lights; forward axis = object **local −Z** in world space; **128** max on GPU | `SceneSpotLight`, `SpotLightComponent`, `MaxSpotLights`; degrees on component, radians in `SceneSpotLight` |
| **SSAO** | Optional screen-space AO before tonemap | `ssaoEnabled`, `ssaoRadius`, `ssaoBias`, `ssaoStrength` — [`VulkanScreenSpaceEffectsPass`](include/spark/render/post/VulkanScreenSpaceEffectsPass.hpp), `post_process.frag` |
| **World sprites** | Alpha quads after opaque scene | `SceneSpriteDraw`, `sprites`, `spriteSortMode` (`SceneSpriteSortMode`) |
| **Particles** | CPU billboards, additive pass | `SceneParticleInstance`, `particles`, `particleCameraRight` / `Up` |
| **Screen UI** | Solid rects + text, three paint layers | `screenRects` / `screenTexts`, overlay, late; `ScreenRectDraw`, `ScreenTextDraw`, `NextUiPaintOrder` |
| **ECS → standard frame** | One-call fill for typical 3D scenes | `world.Rendering().SubmitLit` / `FillLit` (`WorldRendering.hpp`) |
| **Lit options** | Lighting, particles, culling | `LitSceneSubmitOptions` |
| **Lighting preset setup** | Profile + overrides without touching draw lists | `SceneLightingSetup` (`spark/render/lighting/SceneLightingSetup.hpp`) |
| **Shadow participation VO** | Cast/receive intent for materials and draws | `SceneShadowParticipation` (`spark/render/lighting/SceneShadowParticipation.hpp`) |
| **Params validation** | Clamp unsafe lighting / SSAO / fog values | `SceneRenderParams::Sanitize()` |

Gap analysis (more light types, material channels, IBL, caps): [`MATERIALS_AND_LIGHTING.md`](MATERIALS_AND_LIGHTING.md).

#### Recommended lit-scene path

See **[LIT_RENDER_API.md](LIT_RENDER_API.md)**. Typical game code:

```cpp
#include "spark/scene/submit/LitSceneSubmitOptions.hpp"

Spark::LitSceneSubmitOptions opts;
opts.WithDirectionalLight(sunDir, sunColor, sunIntensity).WithSceneTime(sceneTime);
world.Rendering().SubmitLit(context, viewProjection, cameraPositionWorld, opts);
// or: world.Rendering().SubmitLitWithCamera(context, opts);
```

For custom `SceneRenderParams` (editor, demos): `world.Rendering().FillLit(...)`, patch `params`, then `context.SetSceneRenderParams(params)`. Optional: `SceneLightingSetup::ApplyTo(params)` before submit. Call `SceneRenderParams::Sanitize()` when tweaking extremes.

#### Spark core vs C++ standard library

Spark ships its own containers and utilities under `spark/core/` to keep the engine link surface predictable:

| Use | Spark type | Avoid in public engine APIs |
|-----|------------|-----------------------------|
| Dynamic array | `Array<T>` | `std::vector` |
| Hash map | `HashMap<K,V>` | `std::unordered_map` |
| UTF-8 text | `Utf8String` | `std::string` |
| Optional value | `Optional<T>`, `Nullopt` | `std::optional` |
| Callback / lambda storage | `Function<Sig>` | `std::function` |
| Unique ownership | `UniquePtr<T>` | `std::unique_ptr` |
| Shared ownership | `SharedPtr<T>` | `std::shared_ptr` |

Fixed-width integers (`std::uint32_t`, `std::size_t`) and `<cmath>` transcendentals in math headers are still used where they map cleanly to platform ABIs. Demos and third-party interop (e.g. CoreCLR host) may keep `std::string` at boundaries; prefer `Utf8String` / `Array` inside engine code.

### 5.4 Materials and shading

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Lit PBR** | GGX + Fresnel in `scene.frag` | `SceneShadingModel::LitPbr` on `MaterialComponent` / `SceneDrawItem` |
| **Toon / cel** | Stepped diffuse + rim | `SceneShadingModel::ToonCel`, `toonDiffuseBands`, `toonRimIntensity`, `toonRimPower` |
| **Base color map** | Optional albedo texture × tint | `MaterialComponent::SetBaseColorTexture` → `textureLayer` when using `ApplyMaterialComponentToSceneDrawItem` with texture resolution |
| **Normal map** | Tangent-space perturbation (derivative TBN in shader) | `MaterialComponent::SetNormalTexture` → `normalMapLayer` |
| **Occlusion–roughness–metallic** | glTF-style single map: **R** occlusion (modulates ambient), **G** roughness, **B** metallic | `MaterialComponent::SetMetallicRoughnessTexture` → `metallicRoughnessMapLayer` |
| **Emissive** | HDR glow + optional emissive map | `emissiveColor`, `emissiveIntensity`, `SetEmissiveTexture` → `emissiveMapLayer` |
| **Manual draw list** | Set `SceneDrawItem` fields yourself when not using the material helper | Demos that build `draws` by hand |

When resolving textures from components into `sceneTextures`, use **`ApplyMaterialComponentToSceneDrawItem(item, mat, &params)`** (third argument registers optional maps and sets layer indices). The two-argument overload leaves map layers at **−1**.

### 5.5 2D gameplay and rendering

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Sprites** | Textured quads, sorting, optional 2D lighting modes | `SpriteComponent`, `SceneSpriteDraw`, `SpriteLighting2DMode` (`spark/render/sprites2d/SpriteLighting2D.hpp`) |
| **Sprite animation** | Flipbook / state machine / frame hitboxes / sprite events | `SpriteAnimatorComponent`, `Sprite2DCharacterAnimFsmComponent`, `AnimationHitbox2DComponent`, `SpriteAnimationEventReceiverComponent`, `SpriteAnimationEventVfxComponent` |
| **Parallax** | Camera-relative background scroll + optional drift | `ParallaxLayerComponent` (priority 290) |
| **2D camera rig** | Follow, look-ahead, shake offset | `Camera2DComponent`, `Camera2DRigComponent` (300), `ScreenShakeComponent` (295) |
| **Semantic input** | Action maps + runtime polling | `InputActionMapComponent`, `PlayerInputComponent`, `InputActionTypes.hpp` |
| **Game flow** | Win/lose/pause state machine | `GameStateComponent`, `GameFlowTriggerComponent` |
| **Interact / pickup** | Triggers, collectibles, deferred destroy | `TriggerVolume2DComponent`, `TriggerVolume3DComponent`, `InteractableComponent`, `Usable3DComponent`, `PickupComponent`, `AmmoGrant3DComponent`, `WeaponPickup3DComponent` |
| **Gameplay kit** | Shared teams, damage routing, interaction, inventory hooks | `spark/gameplay/GameplayKit.hpp`, `GameplayDamageDeal`, `GameplayInteractionProcessor`, `GameplayInventoryCollectorComponent` — see [`programming-guide/1-overview-architecture/09-gameplay-kit.md`](programming-guide/1-overview-architecture/09-gameplay-kit.md) |
| **Tilemaps** | Multi-layer grids, `Tileset` definitions, TMX import, gameplay grid | `TilemapComponent`, `TilemapGameplayGridComponent`, `TilemapMapSourceComponent`, `TmxImporter`, `ApplyTilemapDocument` |
| **2D camera struct** | Ortho view-projection helper (non-ECS) | `Camera2D` (`spark/scene/camera/Camera2D.hpp`) |
| **2D character motor** | Platformer coyote/jump buffer/one-way | `CharacterController2DComponent`, `OneWayPlatform2DComponent`, `SimulateCharacterControllers2D` |
| **2D grid navigation** | Tilemap A* + click-to-move / chase / patrol | `GridNavAgent2DComponent`, `GridPathFollower2DComponent`, `GridNavTarget2DComponent`, `ProcessGridNavAgents2D`, `ApplyGridNavAgent2DRigidbodyMotion` |
| **Object spawn from markers** | Tilemap object layers → prefabs | `TilemapObjectLayerComponent`, `TilemapObjectSpawnComponent`, `TilemapObjectSpawnRegistry` |
| **Composite views / minimap** | Offscreen ortho capture → HUD texture | `Scene2DCompositeViewComponent`, `VulkanScene2DCompositeCapture`, `RenderTexture` (`Rgba8Unorm` for UI copy) |
| **Parametric sprite FX** | Outline, hit flash, dissolve | `SpriteFx2D`, `SpriteLighting2DMode` 13–15, `sprite.frag` |
| **P0 product demo** | End-to-end grid ARPG teaching path | `GameFlow2DProductPathDemo` (SparkDemo **F**); docs: `programming-guide/8-2d-game/09-2d-gameplay-api-guide.md` |
| **FPS campaign demo** | Multi-map `.sparkscene`, portals, ECS weapons, saves | `FpsCampaign3DDemo` (SparkDemo **#32 / U**); `FpsCampaignSession`, `docs/FPS_CAMPAIGN_ROADMAP.md`, guide: `programming-guide/9-3d-game/11-fps-campaign-components.md` |
| **2D physics & queries** | Grid broad-phase, overlaps, raycasts, arcs | `PhysicsSubsystem`, `PhysicsQueryWorld2D` (see §11) |

### 5.6 3D physics and joints

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Character controller 3D** | Kinematic sphere motor vs static boxes | `CharacterController3DComponent`, `SimulateCharacterControllers3D` (`spark/physics/CharacterController3D.hpp`) |
| **Sphere/capsule vs static boxes/capsules** | Minimal 3D dynamics | `PhysicsSubsystem::Simulate3D`, `DynamicCollider3D`, sphere/capsule colliders, `Rigidbody3DComponent` |
| **Physics material** | Per-body friction/restitution-style data where used | `PhysicsMaterial3DComponent` |
| **Distance joint** | Constraint between bodies | `DistanceJoint3DComponent` |
| **Static broad-phase inclusion** | Which box colliders feed the grid | `ContributesStaticCollider3D` (`spark/physics/Collision3D.hpp`) |

### 5.7 Terrain and sky

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Heightfield terrain** | Procedural or authored height → mesh | `TerrainComponent`, `TerrainMeshGenerator`, settings in `spark/scene/mesh/TerrainGeneratorSettings.hpp` |
| **Sky backdrop** | Box / dome / plane modes | `SkyComponent`, `SceneSkyMode` on draws; often combined with `MeshComponent` |
| **Solid sky tint** | Clear HDR color attachment when no sky draw covers the horizon | `worldClearColorEnabled` + `worldClearColor` (see `TerrainDemo`) |
| **Water (planned)** | Surfaces, waves, buoyancy | [`docs/WATER_ROADMAP.md`](WATER_ROADMAP.md) |
| **Foliage** | GPU instanced grass (`VulkanFoliageInstancedPass`, SSBO 15), `GrassFieldComponent` streaming | [`docs/FOLIAGE_ROADMAP.md`](FOLIAGE_ROADMAP.md) |
| **Opaque mesh instancing** | Rigid props/crowds on lit pass (`RigidMeshInstancedBatchComponent`, `scene_instanced.vert`, SSBO 16) | Collect: `MeshInstancedSceneCollector` |
| **Mesh LOD (submit)** | `MeshLodComponent` → `MeshLodResolve*` in lit collect; optional `paletteUpdateStride` for skinned animation LOD | `spark/scene/lod/` |

### 5.8 Characters and animation

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Skinned mesh** | GPU skinned draws | `SkinnedMeshComponent`, joint palette on `SceneDrawItem` |
| **Skeletal animation** | Clip playback, loop modes, crossfade | `AnimatorComponent` (`AnimLoopMode`, `SetClipIndexWithCrossfade`, `ComputeJointPalette`), `Skeleton` under `spark/animation/` |
| **3D character FSM (M2)** | Locomotion blend tree + combat overlays + AI blackboard | `Character3DAnimFsmComponent` → `AnimatorComponent` (`UpdatePriority` 100 → 200) |
| **3D animation roadmap** | Milestones M1–M6 (API, FSM, blend, events, scale, tooling) | [`docs/ANIMATION_3D_ROADMAP.md`](ANIMATION_3D_ROADMAP.md) — **M1–M4 complete** |
| **Character camera** | Third-person style rig (demos) | `CharacterCameraRig` (`spark/scene/camera/CharacterCameraRig.hpp`) |

### 5.9 UI (retained mode, `spark/ui/`)

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Element tree** | Measure, arrange, paint, hit-test | `IUiElement`, `UiElementBase`, `IUiControlsFactory` (`spark/ui/`) |
| **Controls** | Factory-created widgets | `SparkUiControlsFactory`, `DearImguiControlsFactory` — `Panel`, `Button`, `Slider`, `List`, `TreeView`, `ScrollPanel`, `DockWorkspace`, … |
| **Themes** | Semantic colors for controls | `UiTheme`, `UiThemeCatalog` (`spark/ui/core/`) |
| **Screen canvas** | ECS root + sort order | `UiCanvasComponent` |
| **Input routing** | Hit testing, focus, scroll, capture | `UiInputRouter` via `ProcessUiCanvasesInput` (`spark/ui/runtime/UiScene.hpp`) |
| **Paint → params** | Screen rects/text into `SceneRenderParams` | `PaintUiCanvases`, `SparkUiRenderer`, `UiPaintContext` |
| **Toolkit routing** | Spark native vs Dear ImGui backend | `UiSystem`, `UiToolkitSettings`, `UiBackendKind` |
| **Context menu** | Global overlay RMB menu | `UiContextMenu` |
| **Editor module** | `SparkEditor` — dock shell, hierarchy/inspector/project, scene save/load, play mode | `spark/editor/` — see [`SPARK_EDITOR_PLAN.md`](SPARK_EDITOR_PLAN.md) |
| **Architecture** | Migration complete (Phase 6) | [`GUI_TOOLKIT_ARCHITECTURE.md`](GUI_TOOLKIT_ARCHITECTURE.md) |

### 5.10 Dear ImGui (optional tool UI)

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Build flag** | Link docking-branch ImGui + GLFW/Vulkan backends | `SPARK_ENABLE_IMGUI` (CMake, default ON), `cmake/SparkImGui.cmake` |
| **Frame facade** | `NewFrame` / `Render` without leaking backends into `IGame` | `IImGuiLayer` (`spark/ui/imgui/IImGuiLayer.hpp`) |
| **Vulkan hook** | Record draw lists after screen UI in present pass | `IImGuiVulkanBackend`, `VulkanRenderer::RecordImGuiDrawData` |
| **Input capture** | Gate game pointer when ImGui hovers widgets | `WantsCaptureMouse`, `WantsCaptureKeyboard` |
| **GLFW chaining** | Install callbacks after `GlfwInput::WireToWindow` | `IImGuiLayer::InstallPlatformCallbacks` |
| **Demo** | Docking tool panels + 3D backdrop | `ImGuiShowcaseDemo`, launcher item **20** (hotkey **G**); glTF PBR sample **21** (`GltfSamples3DDemo`, hotkey **Q**); 3D model viewer **22** (`ModelViewer3DDemo`, hotkey **V**) |

ImGui UI must be built in **`IGame::OnRender`** (after engine `BeginFrame`, before `EndFrame`). Retained GUI remains the primary stack for shipped menus and `SparkEditor`.

Programming guide: [`docs/programming-guide/1-overview-architecture/08-ui-and-toolkits.md`](programming-guide/1-overview-architecture/08-ui-and-toolkits.md).

### 5.11 Audio

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Playback stack** | Clip loading, mixing, platform output | `SoundSubsystem`, `SoundEngine`, `SoundMixer`, `ISoundOutput` (`spark/audio/`) |
| **ECS cue** | Gameplay-triggered sounds | `SoundCueComponent` |
| **Asset decode** | WAV → `SoundClip` | `WavDecoder`, `SoundFileLoader` |

### 5.12 AI (optional subsystem)

| Feature | Role | Primary types / paths |
|--------|------|------------------------|
| **Central tick** | Walks agents after your simulation unless reordered | `SimulateGameAi` (`spark/ai/GameAiSubsystem.hpp`) |
| **Agent host** | One component ties blackboard + behaviors | `AiAgentComponent` |
| **Behaviors** | FSM, GOAP, fuzzy logic, steering, grid pathfinding | `spark/ai/fsm/`, `spark/ai/goap/`, `spark/ai/fuzzy/`, `spark/ai/steering/`, `spark/ai/path/` |

Call **`SimulateGameAi(world, timing, context)`** from your game tick when you want ECS-driven AI to run.

### 5.13 C# scripting

**SparkInterop** and C# bindings live in the sibling **spark-sharp** repo (`SPARK_ENGINE_ROOT` → this tree). **ClangSharp** + mirror codegen produce **`Spark.Bindings`**; optional **CoreCLR** hosting (`SparkScriptHost`) loads managed game DLLs. Consumer demos and the Kenney ARPG live in sibling **spark-template** `C#/`. See **`docs/SPARK_SHARP.md`**, **`docs/CSHARP_SCRIPTING.md`**, **`docs/COMPONENT_SCRIPT_CODEGEN.md`**. Core engine CMake has no interop targets; optional **`SparkGameplay`** covers combat/pickups/game-flow. Gameplay without scripting remains **C++** via `IGame` / `GameComponent`.

**Audio / attach order:** `Engine::Run` calls `SoundEngine::Startup()` **before** `IGame::OnAttach`, so `SetBackgroundMusic` / C# `TrySetBackgroundMusic` during attach succeed (BGM no-ops when the mixer is not running).

---

## 6. Runtime Lifecycle (`IGame`)

Your game implements `spark/engine/IGame.hpp`:

| Callback | When |
|----------|------|
| `OnAttach(IEngineContext&)` | Once after window / presenter / input exist. Load assets, build scene. |
| `OnUpdate(FrameTiming, IEngineContext&)` | Every frame **after** input poll. Simulation, physics, gameplay. |
| `OnRender(IRenderFrame&, IEngineContext&)` | After `OnUpdate`, before present. Fill rendering parameters. |
| `OnDetach()` | Shutdown; release external resources if needed. |

`spark/engine/Game.hpp` is a convenient base: it owns a `Scene`, and `OnUpdate` forwards to `GameWorld::UpdateGameObjects` so **any** `GameComponent::OnUpdate` runs automatically.

`FrameTiming` provides `deltaTimeSeconds`, `totalTimeSeconds`, and `frameIndex`.

**Starting the engine:**

```cpp
#include "spark/engine/Engine.hpp"
#include "spark/engine/IGame.hpp"

Spark::Engine engine(Spark::Engine::NewGame<MyGame>());
engine.Run();
```

`Engine::NewGame<MyGame>(...)` wraps your type in `UniquePtr<IGame>`.

---

## 7. Scene, World, and Entities

### 7.1 `GameWorld`

`GameWorld` (`spark/scene/core/GameWorld.hpp`):

- Allocates **`GameObject`** instances (`CreateGameObject` / `DestroyGameObject`).
- Maintains **parent/child** links (`SetParent` on world or object).
- Runs **`UpdateGameObjects`** → each object’s components receive `OnUpdate`.
- **Caches assets** via **`WorldAssets`** (`world.Assets()`): cache + loader surface: `LoadMesh`, `LoadGltf`, `LoadSkinnedGltf`, `LoadTexture`, `RegisterMesh`, `RegisterTexture`, `RegisterGltf`, `RegisterSkinnedGltf`, plus lookups by path/key.
- **Async path:** `world.Assets().RequestGltf` / `RequestSkinnedGltf`, `world.Assets().Pump()` each frame (`SceneManager` uses `world.Assets().Loader()`); caches update only on the main thread.
- Holds **UI fonts** for screen text: `SetUiFont` / `SetUiBoldFont` (used with `TextOverlayComponent` / `SceneRenderParams::uiFont`).

### 7.2 `GameObject`

`GameObject` (`spark/ecs/GameObject.hpp`):

- Named entity (`Utf8String` name).
- **`TransformComponent`** + world matrix: `GetWorldMatrix()` walks the parent chain.
- **`AddComponent<T>(...)`** / **`GetComponent<T>()`** — at most **one** component of a given concrete type per object in the default storage model.
- **Signals:** `EmitSignal` / `OnSignal` on `GameComponent` for sibling chatter (`spark/ecs/Signal.hpp`).

### 7.3 `Scene`

`Scene` (`spark/scene/core/Scene.hpp`) wraps a `GameWorld` and adds **render queries**:

- `ForEachDrawable`, `ForEachSkinnedDrawable`, `ForEachPointLight`, `ForEachSpotLight`, `ForEachSky`, `ForEachTextOverlay`, `ForEachParticleEmitter`, `ForEachUiCanvas`, etc.
- Optional **view-frustum** variants (`SetSpatialPartitionKind`, `ForEachDrawableInViewFrustum`, …) driven by `SceneSpatialPolicyComponent` / `ScenePartitionKind`.

Use these iterators to build **`SceneRenderParams`** manually (demos often do this for full control).

### 7.5 Scene files, runtime load, and async assets

| API | Header | Role |
|-----|--------|------|
| `SceneSerializer` / `SceneDeserializer` | `spark/scene/serialization/SceneSerializer.hpp` | Capture / apply `SceneDocument` (writes **v4**, reads v3 + v4) |
| `SceneManager` | `spark/scene/core/load/SceneManager.hpp` | `LoadSceneFromFile`, `BeginLoadSceneAsync`, `Pump`, `UnloadScene` |
| `GameWorldAssetLoader` | `spark/scene/assets/GameWorldAssetLoader.hpp` | Worker-thread I/O + decode; `Pump(GameWorld&)` commits caches on main thread |
| `SceneInstanceId` | `spark/scene/core/load/SceneInstanceId.hpp` | Opaque id per loaded scene instance; stored on `GameObject` |

Typical async usage from `IGame::OnUpdate`:

```cpp
// member: SceneManager sceneManager_{world};

sceneManager_.Pump();
if (sceneManager_.IsSceneReady(levelId)) { /* play */ }
```

`SceneLoadOptions::additive` defaults to `true`. Set `additive = false` to replace all loaded instances. `assetsRoot` resolves relative mesh/texture paths in the file; v4 `H assets_root` is used when options omit it.

Registered snapshot kinds (28+): Transform, Mesh, Material, `GltfSceneSource` (v1 path or **v2** with glTF instance overrides), lights, cameras, 3D physics, SpawnPoint, tilemap, gameplay, UI canvas, and more — see `SceneSerializer.cpp` `kCaptureOrder`.

**glTF prefabs:** `.sparkscene` files with `gltf_scene` expand at load. Editor save captures only the prefab root plus **v2 override records** (`mesh` / `mat` per glTF node index) so child mesh/material edits persist without serializing the expanded subtree. See [`SPARK_EDITOR_PLAN.md`](SPARK_EDITOR_PLAN.md) §4.1.

**Editor:** `SparkEditor` uses `EditorApplication::SaveSceneToFile` / `OpenScene` with native file pickers and `SceneEditorContentModel` capture predicates.

**Demo:** `SceneEditor3DDemo` uses `SceneManager` for v3/v4 load (async asset decode + `Pump` each frame). Legacy v1/v2 editor format still loads synchronously.

### 7.6 Simulation vs rendering (per frame)

Simulation updates **mutable world state** (`GameWorld`, transforms, physics, components). Rendering **samples** that state (or cached matrices) into an immutable **snapshot** (`SceneRenderParams`) for the GPU. The two concerns meet only at **`IEngineContext::SetSceneRenderParams`**.

```mermaid
sequenceDiagram
    participant Eng as Engine loop
    participant Game as IGame
    participant World as GameWorldScene
    participant ImGui as IImGuiLayer
    participant Ctx as IEngineContext
    participant Presenter as IFramePresenter

    Eng->>Game: OnUpdate
    Game->>World: logic, physics, components
    opt ImGui enabled
        Eng->>ImGui: BeginFrame
    end
    Eng->>Game: OnRender
    Game->>World: queries and matrices
    Game->>Ctx: SetSceneRenderParams
    opt ImGui enabled
        Eng->>ImGui: EndFrame
    end
    Ctx->>Presenter: SetSceneRenderParams
    Eng->>Presenter: PresentFrame
    Note over Presenter: shadows, HDR scene, SSAO, tonemap, UI, ImGui
```

---

## 8. Components (ECS)

All gameplay building blocks inherit **`GameComponent`** (`spark/ecs/GameComponent.hpp`):

- **`Kind()`** returns a **`ComponentKind`** enum value; each subclass defines `static constexpr ComponentKind TypeKind`.
- Lifecycle: **`OnAttach`**, **`OnDetach`**, **`OnUpdate`**, **`OnSignal`**.

Representative **3D / rendering** components:

| Component | Purpose |
|-----------|---------|
| `TransformComponent` | Local TRS; drives `GameObject::GetWorldMatrix`. |
| `MeshComponent` | `SharedPtr<Mesh>` + `SceneMeshSlot` + mesh tint; static drawable. |
| `MaterialComponent` | Shading model, tint, metallic/roughness scalars, emissive; optional **base color**, **normal**, and **ORM** (`SetMetallicRoughnessTexture`) textures. |
| `SkinnedMeshComponent` | Skinned mesh asset; pairs with `AnimatorComponent` for joint palettes. |
| `AnimatorComponent` | Skeletal clip playback: `AnimLoopMode`, crossfade, `IsClipFinished`, `ComputeJointPalette`. |
| `PointLightComponent` | Omnidirectional light; position from world matrix. |
| `SpotLightComponent` | Cone light; axis = **local −Z** in world space; inner/outer cone in **degrees** on the component. |
| `DirectionalLightComponent` | Sun/key light; overrides `SceneRenderParams` directional fields when present during submit. |
| `SkyComponent` | Sky rendering mode + enable flag; used with `MeshComponent`. |
| `TextOverlayComponent` | Screen-space HUD text (separate from GUI canvas). |
| `ParticleEmitterComponent` | CPU particles; standard submit fills `SceneRenderParams::particles`. |
| `TerrainComponent` | Heightfield terrain mesh. |
| `UiCanvasComponent` | Root `IUiElement` tree for retained UI (`spark/ui/`). |

**Gameplay / world policy:**

| Component | Purpose |
|-----------|---------|
| `CollisionComponent` | Simple **local sphere** collider; recenters on `TransformChanged` (`RefreshWorldBounds`). |
| `SceneSpatialPolicyComponent` | Chooses `ScenePartitionKind` for frustum iterators. |
| `AiAgentComponent` | Host for AI blackboard + behaviors (`SimulateGameAi`). |
| `SoundCueComponent` | Queues one-shots; drained by `ProcessSoundCues`. |
| `AudioListenerComponent` | Spatial audio listener pose (priority-based). |
| `HealthComponent` / `DamageableComponent` | Hit points, damage routing, `DamageApplied` / `Died` signals. |
| `GameplayTeamComponent` | Team id for friendly-fire / hostility (`GameplayTeamPolicy` + combat targets). |
| `GameplayInventoryCollectorComponent` | Default `IGameplayInventorySink`; `ItemCollected` signal + optional callback. |
| `InteractableComponent` / `PickupComponent` | Use prompts and auto-collect triggers; deferred destroy after physics; pickup can auto-deliver to collector. |
| `GameStateComponent` / `GameFlowTriggerComponent` | High-level flow states; mediator from triggers/death to state transitions. |
| `InputActionMapComponent` / `PlayerInputComponent` | Semantic input bindings and per-frame action state. |
| `BillboardComponent` | Orients transform toward main camera (priority 50). |
| `DecalProjectorComponent` | Collects `SceneRenderParams::decals` (GPU pass optional). |
| `AnimationEventReceiverComponent` | Clip markers → `SignalId::AnimationEvent`. |
| `AttachmentSocketComponent` | Positions child object at skeleton joint (priority 250). |

**2D rendering & physics:**

| Component | Purpose |
|-----------|---------|
| `SpriteComponent` | 2D sprite drawable + atlas path. |
| `SpriteAnimatorComponent` | Flipbook / clip-style animation. |
| `SpriteLighting2DComponent` | Modes consumed by `SceneSpriteDraw::lightingMode`. |
| `Sprite2DCharacterAnimFsmComponent` | Higher-level 2D character animation state. |
| `SpriteAnimationEventReceiverComponent` / `SpriteAnimationEventVfxComponent` | Sprite clip markers → signals / VFX queue. |
| `AnimationHitbox2DComponent` | Frame-window overlap queries for 2D combat. |
| `ParallaxLayerComponent` | Camera-relative background scroll. |
| `Character3DAnimFsmComponent` | Locomotion / attack overlay for `AnimatorComponent` (add before animator on same object). |
| `TilemapComponent` | Multi-layer tile grid + shared `Tileset` (paint/display cells, per-layer collision/gameplay flags). |
| `TilemapGameplayGridComponent` | Baked walkability + `TilemapGridFrame` for pathfinding (pairs with `GridPathfinder`). |
| `TilemapMapSourceComponent` | Import `.tmx` / `.sparkmap`, hot reload, `pixelsPerWorldUnit`. |
| `TilemapAutotileComponent` / `TilemapTileAnimatorComponent` | Autotile rebuild and animated tile clips. |
| `TilemapObjectLayerComponent` / `TilemapObjectSpawnComponent` / `TilemapObjectGizmoComponent` | Object markers, spawn registry, editor gizmos. |
| `BoxCollider2DComponent` / `CircleCollider2DComponent` | 2D colliders. |
| `PolygonCollider2DComponent` | Convex static polygon (max 16 verts). |
| `TilemapCollider2DComponent` | Bakes static colliders from `TileDefinition` on sibling `TilemapComponent` layers with `contributeCollision`. |
| `Rigidbody2DComponent` | 2D dynamics body. |
| `CharacterController2DComponent` | Platformer motor (coyote, jump buffer, one-way). |
| `OneWayPlatform2DComponent` | Pass-through-from-below marker on static platforms. |
| `TriggerVolume2DComponent` | Dedicated 2D trigger volumes with enter/stay/exit signals. |

**3D physics (minimal solver):**

| Component | Purpose |
|-----------|---------|
| `BoxCollider3DComponent` | Local AABB collider; contributes to **static** broad-phase when body is not dynamic. |
| `CapsuleCollider3DComponent` | Local capsule collider; **static** when body is not dynamic; **dynamic** with `Rigidbody3DComponent`. |
| `SphereCollider3DComponent` | Dynamic **sphere** collider for `PhysicsWorld3D` (preferred if both sphere and capsule are present). |
| `TriggerVolume3DComponent` | Non-blocking box/sphere/capsule volume; `SimulateTriggerVolumes3D` fires enter/exit callbacks and signals. |
| `CharacterController3DComponent` | Kinematic FPS/third-person motor; call `SimulateCharacterControllers3D` (excluded from dynamic sphere solver). |
| `Rigidbody3DComponent` | `Dynamic` / `Static` / `Kinematic`, velocity, gravity scale, **restitution** for the sphere solver. |
| `PhysicsMaterial3DComponent` | Surface parameters for the 3D solver where applied. |
| `DistanceJoint3DComponent` | Distance constraint between two 3D bodies. |

**Camera rigs (ECS):**

| Component | Purpose |
|-----------|---------|
| `CameraComponent` / `Camera2DComponent` | Main 3D / 2D cameras (priority resolves "main"). |
| `Camera2DRigComponent` | 2D follow / bounds / zoom (priority 300); reads `ScreenShakeComponent`. |
| `ScreenShakeComponent` | Composite camera impulses + trauma (priority 295). |
| `SpringArm3DComponent` | 3D orbit arm behind pivot (priority 295). |
| `CameraFollow3DComponent` | 3D smooth follow + look-at (priority 300). |

The authoritative list of kinds is **`enum class ComponentKind`** in `spark/ecs/GameComponent.hpp` (**~141** concrete types + `Unknown` = **142** enum values). Keep `SparkInteropComponentKinds.h` / `SparkComponentKind.g.cs` aligned when adding kinds.

**Full usage reference:** [`docs/programming-guide/1-overview-architecture/07-game-component-reference.md`](programming-guide/1-overview-architecture/07-game-component-reference.md).

Include umbrella **`spark/ecs/Ecs.hpp`** in tooling if you want a single include for registration patterns (headers still remain modular).

### 8.1 Component storage model (mental diagram)

Each **`GameObject`** owns a **closed set** of **`GameComponent`** instances keyed by `ComponentKind`. Components are **not** stored in external archetype arrays (no EnTT-style sparse sets in the open-source tree); instead, **`GameWorld::UpdateGameObjects`** walks active objects and dispatches **`OnUpdate`** to each attached component. Rendering does **not** iterate components directly — it uses **`Scene`** helpers or **`world.Rendering().SubmitLit*`**, which read the same components (`MeshComponent`, `TransformComponent`, …) to emit **`SceneDrawItem`** entries.

```mermaid
flowchart TB
    GW[GameWorld]
    GO[GameObject]
    GC["GameComponent instances"]
    GW -->|"Create / destroy"| GO
    GO -->|"AddComponent / owns"| GC
    GC --> T[TransformComponent]
    GC --> M["MeshComponent / SkinnedMeshComponent"]
    GC --> L["PointLight / SpotLight"]
    GC --> U[UiCanvasComponent]
```

---

## 9. Rendering: Two Common Patterns

### 9.1 Manual: iterate `Scene` → fill `SceneRenderParams`

1. Query framebuffer size: `IEngineContext::GetFramebufferSize`.
2. Build **view-projection** (e.g. `Matrix4::PerspectiveVulkan` × camera view).
3. Clear / reserve fields on `SceneRenderParams` (`draws`, `pointLights`, `spotLights`, `screenTexts`, `sceneTextures`, …).
4. Use `scene.ForEachPointLight`, `ForEachSpotLight`, `ForEachSky`, `ForEachDrawable`, … to push `SceneDrawItem`, lights, etc.
5. Set `params.uiFont` / `params.uiBoldFont` from `world.GetUiFont()` when using text or GUI.
6. Optional: `PaintUiCanvases(world, params, fbW, fbH)` after building the 3D lists if you use `UiCanvasComponent`.
7. **`context.SetSceneRenderParams(params)`** — the presenter uploads and draws.

See `include/spark/demo/ThreeDDemo.hpp` and related demos for full examples (sorting helpers live in `spark/demo/ShellDemoSceneUtil.hpp`).

### 9.2 Convenience: `world.Rendering().SubmitLit*`

`WorldRendering::SubmitLit` / `FillLit` delegate to `LitSceneSubmitter` (`spark/scene/submit/`). They collect sky, rigid meshes, skinned meshes (with `SceneSpatialPolicyComponent` frustum cull when enabled), point/spot lights, particles, and sprites. Materials resolve PBR textures into `SceneRenderParams`. Use **`LitSceneSubmitOptions`** for sun/ambient, sprite sort (`SortOrderThenWorldY` for Y-sort), and `WithSceneForCulling`.

Legacy free functions in `SceneSubmit.hpp` remain for older samples; do not use them in new code.

### 9.3 VulkanRenderer internals (rendering logic)

`VulkanRenderer` (`include/spark/render/core/VulkanRenderer.hpp`, `src/spark/render/core/VulkanRenderer.cpp`) is the default **`IFramePresenter`**. It **orchestrates** the frame graph and scene draw recording; lower-level ownership is split across focused types:

| Type | Role |
|------|------|
| **`VulkanDeviceContext`** | Vulkan instance, physical/logical device, queues, swapchain images |
| **`VulkanFrameSync`** | Per-frame fences, acquire/present semaphores, frames-in-flight indexing |
| **`VulkanFrameCapture`** | Screenshot / video capture hooks |
| **`VulkanSceneDescriptors`** | Scene descriptor pool/layout and per-frame descriptor sets |
| **`SceneLightingResolver`** | Resolves `SceneLightingProfile`, time-of-day, and ambient into GPU-ready lighting (`include/spark/render/lighting/SceneLightingResolver.hpp`) |

Pass implementations live under `include/spark/render/{shadow,scene,post,sprites2d,ui,capture}/` — see the render subfolder table in [`README.md`](../README.md).

#### Frame loop and presentation

- Each engine frame, after `IGame::OnRender`, the loop calls **`PresentFrame()`**, which forwards to **`DrawFrame()`**.
- **`DrawFrame`** follows the usual swapchain pattern: **`vkAcquireNextImageKHR`** → wait/reset fences → **`WriteUniformBuffer`** → **`RecordSceneCommandBuffer`** for the acquired image → **`vkQueueSubmit`** (graphics queue) → **`vkQueuePresentKHR`**.
- **Frames in flight:** `maxFramesInFlight == 2` — there are **two** in-flight fence slots and **paired** uniform/skin SSBO resources indexed by `frameIndex % 2`, while **`renderFinishedSemaphores`** are sized **per swapchain image** so presentation never reuses a semaphore still waited-on by the display stack.
- **Resize:** `NotifySwapchainResize` sets a flag; acquire / present may return **`OUT_OF_DATE`** / suboptimal, triggering **`RecreateSwapchain`** (tear down framebuffers, depth, HDR/SSAO targets, swapchain views, then rebuild pipelines that depend on extent). Pending PNG screenshots are flushed **before** staging buffers are recreated.

#### Frame capture (screenshots & video)

`VulkanFrameCapture` (`include/spark/render/core/VulkanFrameCapture.hpp`) hooks into the tail of `RecordSceneCommandBuffer` after the present render pass:

| Shortcut | Behavior |
|----------|----------|
| **F12** | Queue a PNG readback of the swapchain image to `SPARK_BUILD_ASSETS_DIR/screenshots/spark_YYYYMMDD_HHMMSS.png` |
| **F9** | Toggle MP4 recording (H.264 + AAC) via `VulkanVideoCapture` |

Screenshot path (`VulkanScreenshotCapture`):

1. `RequestScreenshotSave` sets a pending path.
2. Next frame records a GPU copy from the presented swapchain image into a host-visible staging buffer.
3. After the matching in-flight fence signals, `TrySavePendingPngForFlight` converts BGRA rows to RGBA, applies a bottom-right watermark, and writes PNG via `stbi_write_png`.
4. `RecreateSwapchain` calls `FlushPendingCaptures` after `WaitDeviceIdle` so readback completes before staging memory is resized.

**Demo help overlay:** `DemoHelpHud` (`include/spark/demo/DemoHelpHud.hpp`) patches help text into `SceneRenderParams::screenTexts` (not a `TextOverlayComponent`). **Hidden by default** in shell demos; press **H** to toggle globally. **F3** toggles the top-right FPS overlay (also off by default). **TAB** returns to the launcher from any demo.

#### Multi-pass frame graph

`VulkanRenderer` composes several subsystems (`VulkanDirectionalShadowPass`, `VulkanPunctualShadowPass`, `VulkanHdrTonemapPass`, `VulkanScreenSpaceEffectsPass`, `VulkanSceneOpaquePass`, `VulkanSpritePass`, `VulkanParticlePass`, `VulkanScreenUiPass`). One primary command buffer per swapchain image records:

| Stage (order in `RecordSceneCommandBuffer`) | Target / pass |
|---------------------------------------------|----------------|
| **Deferred uploads** | Scene texture array, UI font atlases |
| **Punctual shadow maps** | Spot atlas + point depth array (`VulkanPunctualShadowPass`) |
| **Directional shadow maps** | CSM atlas (`VulkanDirectionalShadowPass`) |
| **HDR scene** | Offscreen **R16G16B16A16** + depth (`VulkanHdrTonemapPass::HdrRenderPass`) — opaque/sky, optional **opaque snapshot** (bindings **13**/**14**), **water** (`VulkanWaterPass`), **transparent resume** (transmission), sprites, particles |
| **SSAO (optional)** | When `ssaoEnabled`: depth copy → fullscreen `post_process.frag` → scratch HDR (`VulkanScreenSpaceEffectsPass`) |
| **Tonemap** | Scratch HDR or scene HDR → swapchain image (`VulkanHdrTonemapPass::RecordTonemap`) |
| **Screen UI** | Solid rects + text in the **present** render pass (`VulkanScreenUiPass`) |
| **Dear ImGui** | Immediate-mode tool overlay in the same present pass (`IImGuiVulkanBackend::RecordDrawData`) when `SPARK_ENABLE_IMGUI` and layer enabled |

Inside the **HDR scene** subpass the renderer switches pipelines:

| Sub-stage | Pipeline / notes |
|-----------|------------------|
| **Scene (opaque + sky)** | Lit mesh pipeline; **sky** pipeline when `SceneSkyMode != None` (relaxed depth — color only; far depth stays at clear `1.0` for water/SSR sky detection). |
| **Opaque snapshot** | When `waterDraws` or `transparentDraws` non-empty: end HDR pass, copy color (+ depth for water) to scratch (`VulkanSceneOpaqueBackground`), resume pass. |
| **Water** | `VulkanWaterPass` — Gerstner surface; samples bindings **13**/**14**; depth test off; discard above-scene in shader. |
| **Scene (transparent)** | When `transparentDraws` is non-empty: lit transparent pipeline after water (`VulkanSceneOpaquePass::RecordTransparent`); transmission samples binding **13**. |
| **Sprites** | Alpha-blended world quads (`SceneSpriteDraw`), sorted by `spriteSortMode`. |
| **Particles** | Additive billboards (`SceneParticleInstance`). |

**Viewport / clip space:** the code uses a **normal positive-height viewport**; Vulkan clip-space Y is corrected in **`Matrix4::PerspectiveVulkan`** (rather than a negative viewport height, which is brittle on some MoltenVK stacks).

#### Scene geometry and draws

- **Static packed mesh:** `CreateSceneGeometry` uploads one **vertex + index** buffer containing the **unit cube**, **ground plane**, and a **sprite quad** topology. `SceneMeshSlot::UnitCube` / `GroundPlane` draws index into that buffer with per-draw **`ModelPushConstants`** (model matrix, albedo, `textureLayer`, `normalMapLayer`, `metallicRoughnessMapLayer`, sky mode, PBR, emissive, skinning summary).
- **Custom rigid meshes:** CPU `Mesh` / `SkinnedMesh` data is packed by **`VulkanCustomMeshPool`** into dynamic vertex/index buffers when the geometry fingerprint changes. Each `SceneDrawItem` with `mesh == Custom` maps to a **`CustomMeshGpuSlice`** (first index, count, vertex offset). When switching demos or submitting params with no custom draws, **`ClearKnownMeshes()`** drops cached CPU mesh pointers so destroyed assets are not repacked.
- **Skinned meshes:** joint matrices are copied each draw into a **per–frame-in-flight storage buffer** (`skinSsboBuffers`, std430 palette, up to **`kMaxSkinJoints` = 128**). Push constants select skinning on the same scene pipeline path.

#### Scene uniforms and textures

- **`WriteUniformBuffer`** fills **`SceneUniformGpu`** via `VulkanSceneUniformWriter` (struct in `include/spark/render/scene/VulkanSceneUniformGpu.hpp`) — view-projection, directional light, camera position, ambient, inverse view-projection, viewport size (shadow V-flip in `.w`), CSM data, cluster grid metadata, IBL params, and time. `SceneLightingResolver::Resolve` may adjust sun/ambient before upload. Punctual lights are uploaded to **cluster SSBOs** (not the UBO).
- **Descriptor set (scene):** binding **0** UBO, **1** scene texture array, **2** skin SSBO, **3** directional shadow atlas, **4**–**5** cluster lights/grid SSBOs, **6**–**8** punctual shadow SSBO + atlases.
- **`RecordSceneTextureUploads`** resizes/stages **RGBA8** textures from `SceneRenderParams::sceneTextures` into the array image when the **pointer set** changes (dirty tracking via `lastSceneUploadedTexturePtrs`), so unchanged frames skip redundant **`vkCmdCopyBufferToImage`**. `FindOrAddSceneTexture` assigns **dense per-frame** layer indices (0…N−1); `SetSceneRenderParams` replaces the merged texture list each submit so demo switches do not retain stale layers.

#### UI recording (`RecordScreenUi`)

Screen-space draws are **not** interleaved arbitrarily: the renderer batches geometry into **CPU scratch buffers**, then issues draws with optional **Vulkan scissor** derived from `ScreenRectDraw` / `ScreenTextDraw` clip rectangles.

Order within the UI pass:

1. **`screenRects`** (solid) → **`screenTexts`** (text)
2. **`screenOverlayRects`** → **`screenOverlayTexts`**
3. **`screenLateRects`** → **`screenLateTexts`** (e.g. dropdowns above semi-transparent parents)

**Font GPU path:** `EnsureUiFontGpuTexture` uploads the CPU `Font` atlas for `uiFont` (and bold layer when available); text draws are skipped if no valid font/image view.

#### Shaders and SPIR-V

The main mesh path loads **`scene.vert.spv`** / **`scene.frag.spv`**; post-processing uses **`post_process.frag.spv`** + **`tonemap.vert.spv`**; UI, particles, and sprites use their own SPIR-V pairs. GLSL sources live under **`shaders/`**; shared includes: `scene_ubo.glsl`, `post_common.glsl`, `clustered_lights.glsl`, `punctual_shadows.glsl`, `ibl.glsl`. See `SHADER_DIR` / `SPV_DIR` in `CMakeLists.txt`.

#### Extending the GPU path

Any change that alters **shader inputs** must stay consistent across three places: **`SceneRenderParams` / draw structs**, **`VulkanRenderer` upload + push/descriptor logic**, and **GLSL** (`*.vert` / `*.frag` sources that compile to the shipped `.spv`). Prefer documenting packed layouts in comments beside **`SceneUniformGpu`** (`VulkanSceneUniformGpu.hpp`) / **`ModelPushConstants`** (`VulkanSceneOpaquePass.hpp`) and the public structs in `SceneRenderParams.hpp`.

---

## 10. Input & Window

From **`IEngineContext`**:

- **`GetInput()`** → `IInput` (GLFW-backed): key/mouse state, cursor capture, etc.
- **`GetWindow()`**, **`GetFramePresenter()`** — rarely needed in gameplay; prefer `SetSceneRenderParams`.

Demos typically toggle **mouse capture** (e.g. **F1**) for first-person cameras. Global shell shortcuts: **TAB** (launcher menu), **H** (help overlay, off by default), **F3** (FPS overlay, off by default), **F9** (video recording), **F12** (screenshot).

---

## 11. Physics APIs (Summary)

Primary entry point: **`PhysicsSubsystem`** (`spark/physics/PhysicsSubsystem.hpp`). Include everything with `spark/physics/Physics.hpp`.

```cpp
PhysicsSubsystem physics;
physics.GetWorld2D().GetSettings().gravityY = -30.0F;
physics.SetBroadPhaseCellSize2D(4.0F);  // keeps queries in sync
physics.Simulate2D(world, timing);
physics.SimulateAll3D(world, timing);
physics.GetQueries2D().RebuildStatics(world);
```

| API | Header | Notes |
|-----|--------|------|
| `PhysicsSubsystem` | `PhysicsSubsystem.hpp` | Facade: 2D/3D worlds, queries, character controllers, triggers |
| `PhysicsWorld2D::Simulate` | `PhysicsWorld2D.hpp` | Broad-phase bake → integrate → static contacts → dynamic pairs → joints |
| `PhysicsQueryWorld2D` | `PhysicsQueries2D.hpp` | Overlap circle/AABB, raycast, arc vs static broad-phase; dynamic overlap queries |
| `PhysicsSubsystem::SimulateAll3D` | `PhysicsSubsystem.hpp` | Rigidbodies → characters → triggers; syncs `PhysicsQueryWorld3D` cell size |
| `PhysicsWorld3D::Simulate` | `PhysicsWorld3D.hpp` | Sphere/capsule dynamics vs static boxes/capsules (skips `CharacterController3DComponent`) |
| `CharacterControllerWorld3D::Simulate` | `CharacterController3D.hpp` | Kinematic character motor: slide + step offset |
| `TriggerVolumeWorld3D::Simulate` | `TriggerVolume3D.hpp` | Enter/exit overlap tests |
| `PhysicsBodyHandoff3D` | `PhysicsBodyHandoff3D.hpp` | Carry/throw kinematic attach; see `PhysicsShowcase3DDemo` |

Deprecated wrappers (`SimulatePhysics2D`, `SimulatePhysics3D`, …) delegate to the classes above.

Simulation code lives under `spark/physics/2d/simulation/` and `spark/physics/3d/simulation/` (`RigidbodyIntegrator2D/3D`, `ContactResolver2D/3D`, `TriggerDispatcher2D`, `JointSolver2D/3D`, `SweptCcd3D`). Colliders and shapes use `…/colliders/` and `…/shapes/` under each dimension.

Colliders are object-oriented: `Collider2D/3D`, `DynamicCollider2D/3D`, baked via `ColliderBakePipeline2D/3D`.

Call these from your **`OnUpdate`** (or from a `GameComponent::OnUpdate`) **after** integrating player intent and **before** relying on transforms for render.

**Static geometry rule (3D):** `ContributesStaticCollider3D` (`spark/physics/Collision3D.hpp`) decides which `BoxCollider3D` / `CapsuleCollider3D` instances enter the broad-phase (non-dynamic rigidbodies or no rigidbody).

---

## 12. UI (`spark/ui/`)

Spark’s retained UI uses an **Abstract Factory** pattern: gameplay builds a tree of `IUiElement` controls from `IUiControlsFactory`, attaches it to **`UiCanvasComponent`**, then drives input and paint each frame.

- **Controls** — create via factory (`SparkUiControlsFactory` or `DearImguiControlsFactory`): `Panel`, `Button`, `Label`, `Slider`, `CheckBox`, `ScrollPanel`, `List`, `MultiSelectList`, `TreeView`, `DockWorkspace`, …
- **Themes** — six built-in presets in `UiThemeCatalog` (`ClassicMint`, `SceneEditorDark`, `HighContrastLight`, `HighContrastDark`, `HighContrastYellowOnBlack`, `TwilightSlate`).
- **Docking** — `IDockWorkspace` / `SparkDockWorkspace` for editor-style left/center/right panes; layout persisted via `EditorLayoutStore`.
- **Paint** — `SparkUiRenderer` adapts `IUiRenderer` → `UiPaintContext` → `SceneRenderParams` for `VulkanScreenUiPass`.
- **Context menu** — `UiContextMenu` global overlay (right-click menus; input via `UiInputRouter`).

```cpp
#include "spark/ui/Ui.hpp"

auto* canvas = uiRoot->AddComponent<UiCanvasComponent>();
canvas->SetRoot(MoveTemp(panel));  // UniquePtr<IUiElement> from factory

ProcessUiCanvasesInput(world, input, fbW, fbH, contentScaleX, contentScaleY);
if (!UiScrollWheelConsumed()) { /* camera zoom */ }
PaintUiCanvases(world, params, fbW, fbH);
```

Sort order: `UiCanvasComponent::SetSortOrder` — lower draws first. Overlay/late layers via `UiPaintContext::PushOverlayLayer` / `PushLateLayer`.

Input gating: `UiConsumesGamePointer()`, `UiPointerOverUi()`, `UiScrollWheelConsumed()`.

See [`GUI_TOOLKIT_ARCHITECTURE.md`](GUI_TOOLKIT_ARCHITECTURE.md) for the full layer diagram and migration phases.

**UI GPU note:** `VulkanScreenUiPass` draws all solid rects then all text per layer (main, overlay, late) for stable Vulkan batching. Dear ImGui draws **after** screen UI in the present subpass when enabled.

---

## 12.1 Dear ImGui (`spark/ui/imgui/`)

Optional when `SPARK_ENABLE_IMGUI=ON` (default):

- **`IImGuiLayer`** — `SetEnabled`, `BeginFrame`, `EndFrame`, `WantsCaptureMouse` / `WantsCaptureKeyboard`, `InstallPlatformCallbacks`.
- **`Ui::UiToolkitSettings`** — `SetPreferred(UiBackendKind::DearImGui | SparkNative)`; switches `UiSystem` active backend. `ShouldProcessSparkUiInput()` returns `false` when Dear ImGui is preferred.
- **Frame contract:** engine calls `BeginFrame` after `OnUpdate`, game builds UI in `OnRender`, engine calls `EndFrame` before `PresentFrame`.
- **Retained ImGui controls** — `DearImguiControlsFactory` paints `ImguiButton`, `ImguiPanel`, `ImguiDockWorkspace`, etc. during `UiSystem::Paint`.

Demo: **`ImGuiShowcaseDemo`** (launcher **#20**, key **G**). **`GltfSamples3DDemo`** (launcher **#21**, key **Q**) — Khronos `DamagedHelmet.glb` with studio HDR sky dome (`studio_small_08_1k.hdr`) and opt-in HDR IBL (`iblUseHdrSkyEnvironment`). **`ModelViewer3DDemo`** (launcher **#22**, key **V**) cycles bundled Khronos glTF samples. See programming guide chapter [UI and Toolkits](programming-guide/1-overview-architecture/08-ui-and-toolkits.md).

---

## 13. Conventions & Types

- **Strings:** gameplay-visible strings often use **`Utf8String`** (`spark/core/Utf8String.hpp`).
- **Ownership:** `SharedPtr` / `UniquePtr` (`spark/core/`) instead of `std::shared_ptr` in hot paths (project style).
- **Collections:** `spark/core/Array.hpp`, `HashMap`, etc.
- **Math:** `Vector2/3/4`, `Matrix4`, `Quaternion`, `Transform` under `spark/math/`.

---

## 14. Learning Path (Recommended Reading Order)

1. `spark/engine/IGame.hpp`, `Game.hpp`, `Engine.hpp`, `IEngineContext.hpp`
2. `spark/scene/core/GameWorld.hpp`, `spark/ecs/GameObject.hpp`, `spark/scene/core/Scene.hpp`
3. `spark/engine/SceneRenderParams.hpp` (what a frame expects on the GPU side)
4. **This guide — §4.1 (class map), §7.4 (sim vs render), §9.3 (`VulkanRenderer` internals), §5 (feature catalog)**
5. `include/spark/render/core/VulkanRenderer.hpp` + `src/spark/render/core/VulkanRenderer.cpp` (implementation detail; large)
6. `include/spark/demo/ThreeDDemo.hpp` — camera + glTF + lights + manual submit pattern
7. `include/spark/demo/GltfSamples3DDemo.hpp` — glTF PBR + HDR sky dome reference
8. `include/spark/demo/ModelViewer3DDemo.hpp` — bundled glTF sample browser
9. `include/spark/demo/PhysicsBallThrow3DDemo.hpp` — minimal **3D physics** (throw spheres)
10. `include/spark/demo/PhysicsShowcase3DDemo.hpp` — **3D physics contract** demo (launcher **#29**, **P**): `SimulateAll3D`, queries, handoff, triggers, CCD, replay
11. `spark/ui/runtime/UiScene.hpp` + `spark/ui/Ui.hpp` — retained UI input/paint and factory controls
12. `docs/programming-guide/1-overview-architecture/08-ui-and-toolkits.md` — retained GUI vs Dear ImGui
13. `docs/programming-guide/1-overview-architecture/09-gameplay-kit.md` — teams, damage, interaction, inventory conventions
14. [`docs/SCENE_AND_RENDERING_GAPS.md`](SCENE_AND_RENDERING_GAPS.md) — C++ public API gaps for scene management and 3D rendering
15. [`docs/programming-guide/5-physics/07-physics-3d-contract.md`](programming-guide/5-physics/07-physics-3d-contract.md) — 3D simulation/query contract and showcase demo map
---

## 15. Extending the Engine Safely

- Prefer **new `GameComponent` types** or **new demos** under `include/spark/demo/` instead of editing `Engine` internals.
- New **GPU data** usually means extending **`SceneRenderParams`** / shaders / `VulkanRenderer` together — keep layouts documented in comments next to structs.

---

## 16. Glossary

| Term | Meaning |
|------|---------|
| `SceneRenderParams` | CPU-side description of one frame’s draws, lights, UI, textures for Vulkan. |
| `SceneMeshSlot` | Built-in mesh bucket (`UnitCube`, `GroundPlane`, `Custom` CPU mesh). |
| `IFramePresenter` | Abstract “present this frame” — implemented by `VulkanRenderer`. |
| `world.Rendering().SubmitLit` | ECS → standard lit `SceneRenderParams` in one call; optional `SceneSpriteSortMode` for Y-sort. |
| `SceneUniformGpu` | std140 UBO (`VulkanSceneUniformGpu.hpp`): matrices, directional + ambient, shadow params, cluster/IBL metadata — must match `scene_ubo.glsl`. |
| `VulkanScreenSpaceEffectsPass` | Optional SSAO: depth copy + fullscreen composite to scratch HDR before tonemap. |
| `SceneSpotLight` | CPU cone light: position, range, **normalized** `directionWorld`, inner/outer **full cone angles in radians**, color, intensity. |
| `ModelPushConstants` | Per-draw push constant block on the main scene pipeline (`VulkanSceneOpaquePass.hpp`): transform, material, `textureLayer`, **normal / ORM layer indices**, sky mode, skinning summary. |
| `DrawFrame` | `VulkanRenderer` implementation: acquire swapchain image, record commands, submit graphics work, present. |

---

*This guide reflects the layout and public surfaces of the Spark tree at the time of writing. For the exact behavior of a subsystem, prefer the header comments next to the type you are calling.*
