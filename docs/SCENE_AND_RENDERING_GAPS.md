# Engine C++ API — Gap Analysis (Scene & 3D Rendering)

Gap analysis for Afire’s **public C++ API** under `include/afire/`. This document is for **gameplay and engine contributors** building with `IGame`, `GameWorld`, `Scene`, and `SceneRenderParams` — **not** editor tooling (`afire/editor/` is out of scope).

Complements [`ARCHITECTURE_AND_DEVELOPER_GUIDE.md`](ARCHITECTURE_AND_DEVELOPER_GUIDE.md) (feature catalog), material/lighting notes in [`MATERIALS_AND_LIGHTING.md`](MATERIALS_AND_LIGHTING.md), and the cross-system action-game view in [`3D_ACTION_GAME_GAPS.md`](3D_ACTION_GAME_GAPS.md).

---

## 1. API surface today

Gameplay code should depend on these headers, not on `VulkanRenderer` internals.

### Application & frame contract

| API | Role |
|-----|------|
| `IGame` | `OnAttach` / `OnUpdate` / `OnRender` / `OnDetach` |
| `Game` | Optional base owning `Scene`; forwards `UpdateGameObjects` |
| `IEngineContext` | `GetInput`, `GetFramebufferSize`, `SetSceneRenderParams`, `TryGetSoundEngine`, `TryGetScene` |
| `IFramePresenter` | Abstract present; default impl is Vulkan (games rarely include this header) |
| `FrameTiming` | `deltaTimeSeconds`, `totalTimeSeconds`, `frameIndex` |
| `SceneRenderParams` | Per-frame GPU snapshot: draws, lights, sprites, particles, UI, textures |

### World & ECS

| API | Role |
|-----|------|
| `GameWorld` | `CreateGameObject`, `DestroyGameObject`, `SetParent`, `UpdateGameObjects`; asset I/O via **`WorldAssets`** (`world.Assets()`) (`Load*` / `Register*`) |
| `GameObject` | `AddComponent<T>`, `GetComponent<T>`, `GetWorldMatrix`, signals |
| `GameComponent` | `OnAttach` / `OnUpdate` / `OnDetach` / `OnSignal`; **97** concrete `ComponentKind` values (+ `Unknown`) — see [component reference](programming-guide/1-overview-architecture/07-game-component-reference.md) |
| `Scene` | Query iterators: `ForEachDrawable`, `ForEachSkinnedDrawable`, lights, sky, GUI, particles; frustum variants |

### Scene → render bridge

| API | Role |
|-----|------|
| `world.Rendering().FillLit` | Walk ECS → fill `SceneRenderParams` (optional `Scene*` for frustum culling) |
| `world.Rendering().SubmitLit` | Fill + `IEngineContext::SetSceneRenderParams` |
| `LitSceneSubmitter` + `SceneSubmitLighting.cpp` / `SceneSubmitMaterial.cpp` / `SceneDrawListSorter.cpp` | Fill orchestration, lighting/material resolve, opaque/transparent partition ([refactor log](SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md)) |
| `ApplyMaterialComponentToSceneDrawItem` | Map `MaterialComponent` textures/scalars onto `SceneDrawItem` |
| `PaintUiCanvases` / `ProcessUiCanvasesInput` | Retained UI → params + input |

### Persistence

| API | Role |
|-----|------|
| `SceneSerializer` / `SceneDeserializer` | Text format **`afire_scene_v4`** (reads v3) |
| `SceneDocument` / `SceneDocumentHeader` | Entity list + optional `name`, `assets_root`, `scene_uid` headers |
| `ComponentSnapshotRegistry` | Pluggable handlers; **28+** kinds registered today |
| `SceneManager` | Runtime load/unload of scene files on one `GameWorld` (additive by default) |
| `GameWorldAssetLoader` | Background decode for glTF, skinned glTF, textures, OBJ; commit via `Pump` |

**v4 file layout:**

```
afire_scene_v4
<entity_count>
H name "My Level"
H assets_root "assets"
H scene_uid <uint64>
E <id> <parentId> "Name"
C <kind> <payload>
...
```

### Assets & spatial

| API | Role |
|-----|------|
| `Mesh`, `SkinnedMesh`, `Skeleton`, `Texture2D`, `Font` | CPU-side assets |
| `WorldAssets::LoadMesh`, `LoadGltf`, `LoadSkinnedGltf`, `LoadTexture` | Path-keyed synchronous load |
| `ScenePartitionKind`, `SceneSpatialPolicyComponent` | Frustum culling mode (BVH, octree, …) |
| `MeshRaycast` | CPU triangle ray tests |

### Cameras & lighting (C++ helpers)

| API | Role |
|-----|------|
| `Camera`, `Camera2D`, `CameraComponent` | View/projection |
| `FlyCamera`, `CharacterCameraRig` | Demo-grade controllers (not ECS components) |
| `PointLightComponent`, `SpotLightComponent`, `DirectionalLightComponent` | Punctual + directional lights → `SceneRenderParams` |
| `SceneLightingProfile` | Outdoor / interior presets for sun, shadows, exposure |
| Directional sun | `DirectionalLightComponent` overrides submit params when present; explicit `SceneRenderParams` fields remain fallback |

### Physics, animation, audio (adjacent APIs)

| API | Role |
|-----|------|
| `SimulatePhysics2D` / `SimulatePhysics3D` | Minimal solvers; call from `OnUpdate` via `PhysicsSubsystem` |
| `PhysicsQueries2D` | Overlap / raycast helpers |
| `AnimatorComponent`, `Skeleton`, `AnimLoopMode` | Skeletal playback, crossfade, joint palette |
| `SoundEngine`, `SoundCueComponent` | Playback stack |
| `SimulateGameAi` | Optional AI tick |

---

## 2. Scene management API gaps

**P0** = blocks shipping most games with only the public API; **P1** = scale/quality; **P2** = polish.

### 2.1 `GameWorld` / `GameObject` / `Scene`

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **Stable handles** | ~~`EntityId` only~~ → **`EntityHandle`** (`id` + generation), `GetHandle`, `TryResolve` / `IsAlive` on `GameWorld` + `WorldEntities` | — |
| **Multi-scene** | ~~Additive only~~ → **`FindSceneByName` / `CollectLoadedScenes` / `CollectSceneRoots`**, `SceneEntityRef` cross-scene weak refs, `GameObject::MarkPersistent` | — |
| **Prefab API** | ~~Pose-only options~~ → **`PrefabOverrideMap`** on `PrefabInstantiateOptions::overrides` (tag/layer/enable/pose by object name); glTF overrides via `gltf_scene` v2 | — |
| **Tags / layers** | ~~Tag string only~~ → **`LayerId` / `LayerMask`**, `GameObject::SetLayer`, query filter + `Scene::FindWithTag` / `FindWithLayer` / `CollectWithLayerMask` | — |
| **Deferred destroy** | Single queue: defer during `UpdateGameObjects`, `PhysicsSubsystem::Simulate*`, `AiSubsystem::RunFrame`; `DestroyGameObjectAtEndOfFrame` enqueues; `FlushPendingDestroyGameObjects` at slice end | — |
| **Component queries** | ~~`GetComponent` only~~ → **`ForEachComponent` / `ForEachWithComponents`**, archetype **`Entities().View<Ts...>().Each(...)`** | — |
| **Enable/disable** | ~~Varying names~~ → **`GameObject::SetEnabled` / `IsEnabledInHierarchy`** (aliases `SetActive`); update + `ForEachActive` / lit submit skip disabled hierarchy | — |

### 2.2 `ComponentSnapshotRegistry` / serialization

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **Handler coverage** | ~~28+ kinds~~ → **~90 handlers** incl. `NavMeshAgent`, `CharacterController2D`, `TriggerVolume2D`, game-flow input | Remaining specialty kinds (foliage/water/audio cues, …) |
| **Asset references** | Paths embedded in snapshots | Stable asset IDs, optional binary format, version migration hooks |
| **Partial apply** | Fail-closed `Apply` + `outError` | Merge into existing world, diff/patch documents |
| **Runtime registration** | ~~fixed set only~~ → **`ComponentSnapshotRegistry::RegisterHandler<T>()`** | — |

Registered today: Transform, Mesh, Material, **`GltfSceneSource`** (v2 instance overrides), DirectionalLight, PointLight, SpotLight, Camera, SkinnedMesh, Animator, Sky, Sprite, SceneSpatialPolicy, TextOverlay, ParticleEmitter, Terrain, 3D/2D physics, tilemap, gameplay, UI canvas, and more — see `ComponentSnapshotRegistry` registration.

**glTF prefab round-trip:** `GltfInstanceNodeComponent` tags expanded nodes; `GltfInstanceOverrides` captures/applies per-node mesh albedo and material slot state on the prefab root’s `gltf_scene` payload without duplicating child entities.

**Runtime load flow:** `SceneManager::BeginLoadSceneAsync` → entities created immediately → asset-dependent components deferred → call `Pump()` each frame until `IsSceneReady`. Sync path: `LoadSceneFromFile` pumps until ready.

### 2.3 Asset loading (`GameWorld`)

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **Async load** | ~~Pump only~~ → **`RequestLoad`**, callbacks, **`AssetLoadPriority`**, **`CancelLoad` / `CancelAllQueued`** | — |
| **No unload** | ~~cache forever~~ → **`AssetHandle`**, `AcquireMesh` / `ReleaseMesh` (+ texture/material/glTF), retain/evict | — |
| **glTF surface** | Rigid + skinned mesh paths | Morph targets, multiple UV sets, animation events, sparse accessors |
| **Material import** | Textures via separate `MaterialComponent` setup | `LoadGltfMaterial` or auto-apply from glTF to `MaterialComponent` |
| **Streaming hooks** | ~~None~~ → **`IAssetStreamer` / `RegionAssetStreamer`** (`LoadRegion` / `UnloadRegion` on `AssetHandle`) | Scene-instance entity streaming + GPU-explicit eviction policy still open |

### 2.4 `Scene` query & culling API

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **Occlusion** | Frustum culling only (`ForEach*InViewFrustum`) | Occlusion query API or prebuilt cell visibility |
| **LOD** | **`MeshLodComponent`** + submit LOD resolve; `Scene::ForEachDrawableLod` / `ForEachSkinnedDrawableLod` (+ frustum variants) | Impostor/billboard tiers (FOLIAGE F4), streaming unload |
| **Light iterators** | Point, spot, directional (`ForEachDirectionalLight`) | Area lights, light probes |
| **Physics overlap from Scene** | ~~separate only~~ → **`Scene::OverlapSphere`**, **`SceneQuery3D`** (mesh AABB + physics) | 2D scene-level overlap parity |
| **Picking** | `Scene::RaycastPick`; **`Scene::Raycast`** / `SceneQuery3D` / `ScenePhysicsRaycast3D` unify mesh + physics | Deformed skinned mesh picks |

### 2.5 Physics API (`afire/physics/`)

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **3D scope** | Spheres/capsules vs static boxes/capsules + dynamic pairs | Meshes, convex hulls, compound colliders |
| **Character controller** | `CharacterController3DComponent` + `SimulateCharacterControllers3D` | Capsule mesh, moving platforms, dynamic body pushes |
| **3D triggers** | Enter / **Stay** / Exit callbacks + signals; physics category/mask bits; **`SetObjectLayerMask`** | — |
| **Triggers** | 2D + 3D enter/stay/exit; **`LayerMask`** object-layer filter on both | — |
| **Fixed timestep** | ~~substeps only~~ → **`PhysicsWorld3D::Step(fixedDt)`**, `PhysicsSubsystem::Step3D` / `StepAll3D`, `EnableFixedStep` + accumulator `Simulate` | — |
| **Determinism** | ~~undocumented~~ → stable `EntityId` body/collider ordering (`stableSimulationOrdering`), **`SimulationRng`**, contract in [physics-3d-contract](programming-guide/5-physics/07-physics-3d-contract.md) (A4 / A4b / A5) | Bit-identical cross-platform floats still not claimed |
| **Dynamic–dynamic CCD** | ~~statics only~~ → relative-motion swept CCD vs other rigidbodies + optional character controllers (`Rigidbody3DComponent::continuousCollision`, `sweptDynamicCcdBinaryIterations`, `ccdAgainstCharacterControllers`) | Mesh/convex CCD; speculative contacts |
| **Contact callbacks** | Restitution/friction on materials | Per-contact notify hooks (game implements spin/grip on top) |
| **Kinematic authority** | Character controller + rigid bodies | Documented attach/release/handoff between kinematic motor and dynamic bodies |
| **Simulation isolation** | Single global `PhysicsWorld3D` per `GameWorld` | Per-scene or paused sim domains; replay mode without advancing live world |
| **Unified queries** | ~~separate only~~ → **`Scene::Raycast` / `OverlapSphere`** + `SceneQuery3D` | Keep `PhysicsQueries*` for low-level filters |
| **Procedural / AI modeling** | ~~none~~ → **AfireForge v1.1** (`ForgeLang`, Manifold `carve`/`keep`, `paint()` + embedded albedo, `GltfBinaryWriter`, `ForgeModelingSubsystem`, Passthrough `IForgePromptProvider`; demo #33) | HTTPS cloud prompt transport; editor Forge panel; clip library; multi-material glTF export; local LLM provider — see [`FORGE_ROADMAP.md`](FORGE_ROADMAP.md) |

### 2.6 Animation API (`afire/animation/`, `AnimatorComponent`)

**Baseline (implemented):** 1D speed blend tree, crossfade, `Character3DAnimFsmComponent`, directional locomotion (`LocomotionController`), animation layers (`AnimationLayerStackComponent`), root motion (`RootMotionComponent`), clip events (`AnimationEventReceiverComponent`), attachments, foot IK + aim IK — see [`ANIMATION_3D_ROADMAP.md`](ANIMATION_3D_ROADMAP.md) M1–M5.

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **2D parameter blend** | 1D speed + cardinal/directional clips | Two-parameter blend (e.g. speed × move angle) without discrete sector pops |
| **General animation graph** | Combat/locomotion FSM components | Data-driven `AnimationGraph` / state machine component (serializable, game-defined states) |
| **Layer authoring** | Runtime layer stack + masks | Snapshot handlers + editor workflow for masks/stacks |
| **Joint by name** | Joint index on sockets | Stable `FindJoint("RightHand")` across assets |
| **Root motion arbitration** | Root motion + character motor both exist | Policy for when clip drives vs motor drives (plant, release, physics handoff) |
| **Reach / carry IK** | Aim IK, foot IK | Two-hand reach, look-at chain extensions (game sets targets) |
| **Animation LOD** | Skinned budget + per-LOD `paletteUpdateStride` on `MeshLodComponent` (M7-07 partial) | Hz-based tiers, identical-rig batching |
| **2D velocity blend** | `Sprite2DCharacterAnimFsmComponent` discrete states | Blend sprite clips by velocity vector (top-down / side-view) |
| **Retargeting** | Single skeleton per asset | Cross-skeleton clip retarget (deferred spike in M5-11; tracked in M7) |

### 2.8 AI API (`afire/ai/`, `SimulateGameAi`)

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **3D navmesh** | `NavMeshAgentComponent` (patrol + grid A* helper), 2D `GridNavAgent2D` | Baked mesh navigation on XZ with dynamic obstacles |
| **Group coordination** | Per-agent `AiAgentComponent`, FSM/GOAP/steering | Squad blackboard, generic role slots (game assigns meaning) |
| **Spatial reasoning** | Perception FOV/hearing | Lanes, occupancy grids, influence fields as reusable query helpers |
| **Target assignment** | Manual blackboard keys | Claim/release target API to avoid duplicate pursuit |
| **Perception memory** | Instantaneous sight tests | Last known position, stale time, forget rules |
| **Deterministic AI tick** | ~~frame dt only~~ → **`AiSubsystem::Step` / `EnableFixedStep`** (K7) | Bit-identical cross-platform still not claimed |
| **Dynamic steering obstacles** | Static avoidance | Other moving agents as first-class steering obstacles |
| **Serialization** | — | `AiAgent`, nav, perception snapshot handlers |

Tracked in [`OPEN_WORLD_ACTION_ROADMAP.md`](OPEN_WORLD_ACTION_ROADMAP.md) **Phase K**.

### 2.7 Gameplay layer

| Area | Current API | Remaining gaps |
|------|-------------|----------------|
| **`afire/gameplay/` kit** | `GameplayKit.hpp` — teams (`GameplayTeamComponent`, `GameplayTeamPolicy`), damage (`GameplayDamageDeal`, `GameplayDamageApplier`, `GameplayDamageEvent`), interaction (`GameplayInteractionProcessor`, `ProcessInteractables2D`), inventory hooks (`GameplayInventoryCollectorComponent`, `GameplayPickupDelivery`, `SignalId::ItemCollected`) | No built-in **inventory UI**, item defs, equipment slots, or quest graph; damage **types**/armor/crit/status are game-specific; team/collector **serialization** not guaranteed in all snapshot handlers |
| **Combat targets** | `Combat2DTarget` / `Combat3DTarget` team-aware via default policy | Custom per-weapon friendly-fire rules need explicit `SetTeamPolicy()` or game-side checks |
| **Vitals** | `HealthComponent`, `DamageableComponent`, signals | No shared **death/respawn** state machine beyond components |

Programming guide: [`programming-guide/1-overview-architecture/09-gameplay-kit.md`](programming-guide/1-overview-architecture/09-gameplay-kit.md).

---

## 3. Rendering API gaps (`SceneRenderParams` & submit path)

Games control rendering through **`SceneRenderParams`** and submit helpers — not through Vulkan types.

### 3.1 `SceneDrawItem` / submit model

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **Transparency queue** | `transparentDraws` + `SceneTransparentSortMode`; `renderQueue = Transparent` on partitioned draws | Per-material render queue override API |

**Regression tests:** `tests/scene/TransparentPassPartitionTest.cpp` — opacity / `alphaBlend` / `transmissionFactor` partition, sky exclusion, `BackToFrontByDepth` vs `None`, and `VulkanSceneOpaqueSnapshot::IsRequired` (opaque HDR copy before water + transparent).
| **Render layers / queues** | `DrawableSortKey` + `SceneRenderQueue` on `SceneDrawItem` (meshes, water, skinned); sprites/tilemaps share `DrawableSortResolver` | Bitmask `layerMask` for selective passes; dedicated UI-only geometry queue (screen UI stays on `ScreenRectDraw`) |
| **Instancing** | One `SceneDrawItem` per object; **rigid mesh instancing** on main opaque lit pass (`RigidMeshInstancedBatchComponent`, binding **16**, `scene_instanced.vert` + `scene.frag`); foliage pass (F1) | Skinned / GPU-driven MDI crowds; see [`FOLIAGE_ROADMAP.md`](FOLIAGE_ROADMAP.md) F4-08 |
| **Velocity trails** | CPU particles | Entity-attached ribbon/trail module (speed-readable motion) — see [`VFX_ROADMAP.md`](VFX_ROADMAP.md) P6 |
| **LOD selection** | **`MeshLodResolveRigidDraw` / `MeshLodResolveSkinnedDraw`** in lit submit | Instanced LOD bucketing (F4), GPU select |
| **Foliage (grass / trees)** | `GrassFieldComponent`, `FoliageInstancedMeshComponent`, foliage pass (binding **15**), demos **#27–28** | Per-chunk foliage LOD buckets, tree instancing (F3–F4) — [`FOLIAGE_ROADMAP.md`](FOLIAGE_ROADMAP.md) |
| **Custom shaders** | `SceneShadingModel::LitPbr` / `ToonCel` | Material shader graph or `userShaderId` escape hatch |

### 3.2 `SceneRenderParams` limits

| Field / cap | Value | Gap |
|-------------|-------|-----|
| `sceneTextures` | 16 RGBA8 layers | No bindless handle; games with many unique materials must atlas or batch |
| `sceneHdrTextures` | 8 linear float layers (`.hdr` equirect) | Separate upload path; set `SceneDrawItem::textureIsHdr` when indexing HDR layers |
| `worldClearColor` | Solid HDR background clear | No gradient/skybox mesh — single RGB color only |
| `MaxPointLights` | 256 | OK for forward; no API to prioritize / cull lights per tile |
| `MaxSpotLights` | 128 | Same |
| Punctual shadows | Max 2 point + 4 spot per frame | **`shadowPriority`** on `PointLightComponent` / `SpotLightComponent` → `ScenePointLight` / `SceneSpotLight`; higher wins, tie-break = camera heuristic (`PunctualShadowSelection.hpp`) |
| Skinned instancing | 128 joints per draw | No multi-draw skinned instancing for duplicate agents |
| `MaxSprites` | `8192` via `Scene2DRuntimeLimits` | Hard cap; spill = drop + one `stderr` line per process (`Scene2DSubmitCaps`); batching API TBD (§3.6) |
| `MaxTilemapTiles` | `65536` culled instances / frame | Same spill path; split maps or chunk streaming before scaling past cap |
| `MaxFoliageInstances` | `32768` (foliage SSBO) | No per-blade LOD in foliage pass; use distance fade + chunk budgets |
| `MaxRigidMeshInstances` | `4096` (opaque lit instancing SSBO) | No skinned/GPU-indirect crowds (F4-08) |
| `maxGrassInstancesPerFrame` | default **2400**; demos raise via `SceneRenderParams` | Global trim applies to `GrassFieldComponent` batches only |
| Skinning | 128 joints per draw (`Skeleton::MaxJoints`) | No multi-draw skinned instancing |
| Custom meshes | `SceneMeshSlot::Custom` + `VulkanCustomMeshPool` GPU upload | No persistent `GpuMeshHandle` owned by game code; pool clears cached mesh pointers when params have no custom draws (demo switch safe) |

### 3.3 Materials (`MaterialComponent` → `SceneDrawItem`)

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **glTF extensions** | Core PBR + emissive + **clearcoat**, **transmission** (screen-space), **iridescence**, **material variants**, `normalTexture.scale` | Sheen, specular-glossiness, true multi-layer transmission / OIT |
| **Second UV** | Single UV in mesh | `uv1` channel on `Mesh` / material |
| **Decals** | `DecalProjectorComponent` → `SceneRenderParams::decals` + `VulkanDecalPass` (depth reproject, albedo/ORM-tint) | Deferred decal list on meshes; multi-material ORM g-buffer blend |
| **Directional light ECS** | `DirectionalLightComponent` + `world.Rendering().FillLit` override | Multiple directional lights with blending / priority |
| **Reflection probes** | `iblEnabled` + env layer index | `ReflectionProbeComponent`, blend weights per object |
| **Material instances** | Per-object `MaterialComponent` | Shared `MaterialAsset` + instance overrides |

### 3.4 Lighting & atmosphere (params-level)

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **Post stack** | `ssaoEnabled` + tonemap exposure | `bloomStrength`, `vignette`, color grading LUT slot on params |
| **Motion / exposure** | Tonemap exposure scalar | Optional motion blur, exposure compensation for fast camera pan |
| **Fog** | None | `fogColor`, `fogDensity` / height fog on `SceneRenderParams` |
| **Contact shadows** | None | Toggle + tunables on params |
| **Time of day** | `useTimeOfDay`, `timeOfDay` | `TimeOfDayDriverComponent` + `ProcessTimeOfDayDrivers` (submit path); GPU uses existing analytic sun |
| **Regional fog** | `fogEnabled`, `fogColor`, `fogDensity`, … | `FogVolumeComponent` → `SceneRenderParams` (data path; Vulkan fog pass optional) |
| **Regional post** | SSAO / exposure overrides | `PostProcessVolumeComponent` at camera position |
| **Area lights** | None | `RectLightComponent` |

Details: [`LIGHTING_AND_SHADOWS.md`](LIGHTING_AND_SHADOWS.md), [`MATERIALS_AND_LIGHTING.md`](MATERIALS_AND_LIGHTING.md).

### 3.5 Cameras & viewports (params-level)

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **Single view** | One `viewProjection` on params | `SceneRenderParams` **array** for split-screen / picture-in-picture — OPEN_WORLD D8 |
| **Offscreen targets** | `RenderTexture` token (limited) | First-class multi-pass submit: mirrors, minimap, replay buffer, UI 3D portraits — OPEN_WORLD D8 |
| **Camera director** | `CameraFollow3D`, `SpringArm3D`, demo rigs | Blend cuts, weighted targets, spline paths, collision pull-in policy — OPEN_WORLD D9 |
| **Viewport rect** | `worldViewportScissor*` (clip rect) | Sub-rect render without scissor hack; normalized viewport on params |
| **Orthographic 3D** | `Camera` supports it | First-class in `world.Rendering().SubmitLit` + shadow fitting |

### 3.6 2D / UI render API (runtime)

**Authoritative caps:** `Scene2DRuntimeLimits` (mirrored on `SceneRenderParams`). Product submit paths must use `Scene2DSubmitCaps` (`HasSpriteCapacity`, `Notify*CapacityReached`) — not raw array sizes.

| Resource | Cap | Spill strategy (today) | Before you exceed the cap |
|----------|----:|------------------------|---------------------------|
| **Sprites** | 8192 | Drop additional quads for the frame; log once per process | Frustum cull (`SceneSpriteTileCull`), Y-sort only visible actors; move static art to **tilemaps**; pool UI quads; avoid 1 GO per grass blade |
| **Tilemap layer draws** | 64 | Stop submitting further layer entries; log once | Split TMX into multiple roots (foreground / background); composite views for minimap |
| **Tile instances** | 65536 | Stop appending culled tiles; log once | Camera culling (default), smaller maps, **chunked maps** (editor roadmap), lower layer count |
| **Particles** | 8192 | Drop instances; log once | Lower `ParticleEmitterComponent::SetMaxParticles`, VFX pools, sprite-layer particles share sprite cap |
| **Scene texture layers** | 16 | `findTexture` fails → `textureLayer = -1` (magenta skip) | Atlases, material libraries, fewer unique textures per frame |
| **UI textures** | 16 | `AcquireUiTextureLayer` returns `-1` | Atlas UI sprites |
| **Composite views** | 4 | Skip extra `Scene2DCompositeViewDesc` | Minimap + fog only; no duplicate captures |

**Planned (not implemented):** instancing / batching APIs to raise effective throughput without raising GPU SSBO size (`kMaxQuadInstancesGpu = MaxSprites + MaxTilemapTiles` in `VulkanSpriteInstanceGpu.hpp`). Order of work:

1. **P1 — `SpriteDrawableBatch` / merged static quads** — one `SceneSpriteDraw` with instance buffer for props sharing material + atlas (keeps sort key).
2. **P1 — Tile chunk components** — multiple `TilemapComponent` roots with spatial unload (see tilemap editor roadmap Phase D).
3. **P2 — GPU multi-draw indirect** for identical tile layers (same atlas + blend).
4. **P2 — `SubmitSpritesBatched` public helper** — gameplay pushes N instances without N ECS sprites.

Until P1 exists, treat **8192 sprites** and **65536 tile instances** as hard per-frame ceilings in shipping content.

| Gap | Current API | Missing API / behavior |
|-----|-------------|------------------------|
| **Sprite batching** | Per-sprite `SceneSpriteDraw` + spill via `Scene2DSubmitCaps` | `SubmitSpritesBatched` / `SpriteDrawableBatch` (see spill table) |
| **GUI paint order** | `paintOrder` on draws; GPU pass batches rects then text per layer | Documented limitation; no `ForceInterleavedUiPaint` flag |
| **World-space UI** | Screen-space `UiCanvasComponent`, `TextOverlayComponent`, and `screen*Texts` layers only | Retained world-space canvas / billboard layout component |

**Floating combat text (action games):** use **`FloatingCombatTextPresenter`** + `TryWorldToScreenPixels` → `screenOverlayTexts` (screen-projected, tracks camera), or pooled **`SpriteComponent`** digit quads for atlas-native motion. Do **not** use `UiCanvas` for per-hit popups. Guide: [`05-camera-hud.md`](programming-guide/8-2d-game/05-camera-hud.md#floating-damage-numbers-world-space).

---

## 4. Cross-cutting API design gaps

| Gap | Impact |
|-----|--------|
| **No render abstraction enum** | Games include `SceneRenderParams` Vulkan-specific comments (clip Y, shadow flip) |
| **No job system** | All load, cull, submit on main thread |
| **No event bus** | `EmitSignal` is per-object only; no world-level `Subscribe<CollisionEvent>` |
| **Input / state recording** | — | Ring buffer of sim state + input for replay playback (depends on fixed step — A4) |
| **C# scripting surface** | Most gameplay components have `FromInterop` mirrors; see `binding-coverage.json` for remaining gaps |
| **Error reporting** | `LoadMesh` returns empty `SharedPtr`; no `LoadResult` with error code / message |
| **Thread safety** | `GameWorld` is main-thread only; not documented on public headers |

---

## 5. Recommended API evolution order

Prioritized for **C++ game authors** (no editor dependency):

| Phase | Public API work | Unlocks |
|-------|-----------------|---------|
| **1** | ~~Serialization handlers for lights, sprites, 3D physics, terrain~~; extend for `UiCanvas`, `Tilemap`, 2D physics, `AiAgent`, … | Save/load real gameplay scenes |
| **2** | ~~`DirectionalLightComponent`; `Scene::RaycastPick`~~ | Less boilerplate in `OnRender` |
| **3** | ~~Transparent draw list + sort on `SceneRenderParams`~~ | Glass, foliage, alpha meshes (opaque HDR copy + resume pass for transmission) |
| **4** | ~~`AssetHandle` + async `RequestLoad*`~~ → **Done**; ~~`IAssetStreamer` / region lifecycle~~ → **Done** (`RegionAssetStreamer`) | Staged collision-first load (B4), region overlay state (B5) |
| **5** | `EntityId` + deferred destroy | Safer gameplay code |
| **6** | ~~Instancing fields on submit path~~ (rigid opaque **partial**); foliage F1 done | Skinned/GPU-driven crowds, foliage LOD buckets |
| **7** | `RenderTexture` / multi-view `SceneRenderParams` | Mirrors, split-screen, replay viewport (OPEN_WORLD D8) |
| **8** | ~~Fixed timestep + determinism hooks~~ → **Done** (`Step`, stable order, `SimulationRng`) | ~~Replay input ring (A4c)~~ → **`InputReplayRingBuffer` / `SimulationInputDomain`** |
| **9** | 3D navmesh + group AI primitives | Many agents, team-scale games (OPEN_WORLD Phase K) |
| **10** | General animation graph + 2D blend | Analog locomotion, data-driven actions (`ANIMATION_3D_ROADMAP` M7) |

---

## 6. Strengths to preserve

- **`IGame` + `IEngineContext`** — small, stable gameplay boundary.
- **`SceneRenderParams` snapshot** — simulation and GPU stay decoupled; easy to test fill logic.
- **`Scene` iterators + `SceneSubmit`** — opt-in manual path or one-call submit.
- **`ComponentSnapshotRegistry`** — extend serialization without changing `SceneSerializer` signature.
- **Header modularization** — `afire/ecs/components/<domain>/`, `afire/scene/`, `afire/engine/` compose without monolithic include.

---

## 7. Related documents

| Doc | Focus |
|-----|-------|
| [`ARCHITECTURE_AND_DEVELOPER_GUIDE.md`](ARCHITECTURE_AND_DEVELOPER_GUIDE.md) | Full API catalog and frame flow |
| [`MATERIALS_AND_LIGHTING.md`](MATERIALS_AND_LIGHTING.md) | Material channels and shader limits |
| [`LIGHTING_AND_SHADOWS.md`](LIGHTING_AND_SHADOWING.md) | Shadow/light implementation status |
| [`ANIMATION_3D_ROADMAP.md`](ANIMATION_3D_ROADMAP.md) | Animation API roadmap |
| [`OPEN_WORLD_ACTION_ROADMAP.md`](OPEN_WORLD_ACTION_ROADMAP.md) | Long-horizon streaming, rendering scale, physics, AI (Phases A–K) |
| [`VFX_ROADMAP.md`](VFX_ROADMAP.md) | Particles, trails, composited effects (P6 trails) |
| [`FOLIAGE_ROADMAP.md`](FOLIAGE_ROADMAP.md) | Instancing, impostors, crowd-scale LOD |
| [`3D_ACTION_GAME_GAPS.md`](3D_ACTION_GAME_GAPS.md) | Animation + materials + scenes for 3D action games |
| [`CSHARP_SCRIPTING.md`](CSHARP_SCRIPTING.md) | Managed interop surface |

---

*Last updated: 2026-08 — glTF KHR extensions (clearcoat, transmission, iridescence, variants), BRDF LUT, screen-space transmission, `world.Rendering().FillLit` in `TimeOfDayDemo`. See [`programming-guide/1-overview-architecture/07-game-component-reference.md`](programming-guide/1-overview-architecture/07-game-component-reference.md).*
