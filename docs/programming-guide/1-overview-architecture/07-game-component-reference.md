# Game Component Reference

Complete reference for built-in `GameComponent` types in Afire (`ComponentKind` in `GameComponent.hpp` — **142** enum values including `Unknown`, **~141** concrete kinds). Every component has exactly one `ComponentKind` value; lookup uses `GetComponent<T>()` which matches `T::TypeKind`. Keep `AfireInteropComponentKinds.h` / `AfireComponentKind.g.cs` in sync when adding kinds.

**Includes:** `#include "afire/ecs/Ecs.hpp"` (umbrella) or the specific header under `afire/ecs/components/`.

**Subsystem tick order (typical frame):**

1. `UpdateGameObjects` — component `OnUpdate` (billboards, springs, …)
2. `PhysicsSubsystem::Simulate2D` / `SimulateAll3D` (+ character controllers, triggers)
3. `SimulateGameAi` — `ProcessGridNavAgents2D`, `ProcessNavMeshAgents`, `ProcessPerceptionSensors`, then `AiAgentComponent`
4. `ProcessSoundCues` — `ProcessAudioListeners`, `ProcessAmbientZones`, cue flush
5. `world.Rendering().FillLit` — `ProcessTimeOfDayDrivers`, regional fog/post volumes, lighting resolve

---

## How to use this reference

Each built-in component has:

- A **header** under `include/afire/ecs/components/` (C++ authoritative API).
- A **`ComponentKind`** constant used by `GetComponent<T>()`.
- Optional **script mirrors** when listed in afire-sharp `component-script-catalog.json`.

### Discovering APIs in C\# and Python

| Step | C\# | Python |
|------|-----|--------|
| Find component | `Afire.Bindings` → `Components/FromInterop/*.g.cs` | `afire/components/` wrappers |
| Add on object | `gameObject.Add<SpriteComponent>()` or `AddSprite(...)` shorthand in `CppMirrors.g.cs` | `go.add_sprite(...)` etc. |
| Method surface | Catalog JSON → generated partial classes | Same catalog → `AfireInterop` exports |

Regenerate after engine changes: `afire-sharp/tools/generate-csharp-bindings.sh` with `AFIRE_ENGINE_ROOT` set.

### Concept: attach and query

### C++

```cpp
#include "afire/ecs/Ecs.hpp"

GameObject* go = world.CreateGameObject();
auto* tr = go->AddComponent<TransformComponent>();
auto* health = go->AddComponent<HealthComponent>();
health->SetMaxHealth(100.0F);

if (HealthComponent* h = go->GetComponent<HealthComponent>()) {
    h->ApplyDamage(10.0F);
}
```

### C\#

```csharp
var go = world.CreateGameObject("Enemy");
go.GetOrAddTransform();
var health = go.AddHealth();
health.SetMaxHealth(100f);
go.GetComponent<HealthComponent>()?.ApplyDamage(10f);
```

### Python

```python
go = world.create_game_object("Enemy")
go.get_or_add_transform()
health = go.add_health()
health.set_max_health(100.0)
go.get_component_health().apply_damage(10.0)
```

### Concept: iteration without a query language

### C++

```cpp
world.Entities().ForEachActive([&](GameObject* o) {
    if (o == nullptr) return;
    if (PickupComponent* p = o->GetComponent<PickupComponent>()) {
        (void)p;
    }
});

// Or only owners with a given component:
world.Entities().ForEachComponent<PickupComponent>([&](GameObject* o, PickupComponent& pickup) {
    (void)o;
    (void)pickup;
});
```

### C\#

```csharp
foreach (var go in world.EnumerateActiveGameObjects())
{
    var pickup = go.GetComponent<PickupComponent>();
    if (pickup is not null) { }
}
```

### Python

```python
for go in world.enumerate_active_game_objects():
    pickup = go.try_get_component_pickup()
    if pickup is not None:
        ...
```

### Folder → concern map

| If you are building… | Start in this folder |
|----------------------|----------------------|
| 2D platformer | `physics/`, `input/`, `gameplay/`, `camera/` |
| Top-down grid game | `tilemap/`, `ai/`, `gameplay/` |
| 3D action | `rendering/`, `physics/`, `animation/`, `lighting/` |
| Tool/UI mode | `ui/` + [UI and Toolkits](08-ui-and-toolkits.md) |

### Component usage guides (Part 7)

Detailed **C++ / C\# / Python** examples — see **[Part 7: Game Components Usage](../7-game-components-usage/00-introduction.md)**:

| Guide | Chapter |
|-------|---------|
| 2D rendering | [01-2d-rendering.md](../7-game-components-usage/01-2d-rendering.md) |
| 3D rendering | [02-3d-rendering.md](../7-game-components-usage/02-3d-rendering.md) |
| Tilemap | [03-tilemap.md](../7-game-components-usage/03-tilemap.md) |
| Lighting | [04-lighting.md](../7-game-components-usage/04-lighting.md) |
| Camera | [05-camera.md](../7-game-components-usage/05-camera.md) |
| Physics 2D | [06-physics-2d.md](../7-game-components-usage/06-physics-2d.md) |
| Physics 3D | [07-physics-3d.md](../7-game-components-usage/07-physics-3d.md) |
| Animation | [08-animation.md](../7-game-components-usage/08-animation.md) |
| Input & gameplay | [09-input-and-gameplay.md](../7-game-components-usage/09-input-and-gameplay.md) |
| AI, audio, world | [10-ai-audio-world.md](../7-game-components-usage/10-ai-audio-world.md) |

The sections below document **every** built-in component alphabetically by folder (field-level API). Cross-links: [2D gameplay API](../8-2d-game/09-2d-gameplay-api-guide.md), [2D components handbook](../8-2d-game/10-2d-components-handbook.md).

---

## Quick index

| Folder | Components |
|--------|------------|
| [Core](#core) | `TransformComponent` |
| [Rendering](#rendering) | `Mesh`, `Material`, `SkinnedMesh`, `Sprite`, `Tilemap`, `Sky`, `Terrain`, `WaterBody`, `ParticleEmitter`, `TextOverlay`, `Billboard`, `DecalProjector`, `FogVolume`, `PostProcessVolume`, `BlendMode`, `RenderLayer`, `SortingGroup`, `SpriteLighting2D`, `Scene2DCompositeView`, `ParallaxLayer` |
| [Tilemap](#tilemap) | `TilemapGameplayGrid`, `TilemapTileAnimator`, `TilemapAutotile`, `TilemapObjectLayer`, `TilemapObjectSpawn`, `TilemapObjectGizmo`, `TilemapMapSource` |
| [Lighting](#lighting) | `DirectionalLight`, `PointLight`, `SpotLight` |
| [Camera](#camera) | `Camera`, `Camera2D`, `Camera2DRig`, `CameraBounds2D`, `ScreenShake`, `CameraFollow3D`, `SpringArm3D` |
| [Physics 2D](#physics-2d) | `BoxCollider2D`, `CircleCollider2D`, `PolygonCollider2D`, `Rigidbody2D`, `CharacterController2D`, `OneWayPlatform2D`, `TriggerVolume2D`, `Hurtbox2D`, `Projectile2D`, `TilemapCollider2D`, `PhysicsMaterial2D`, `DistanceJoint2D`, `HingeJoint2D` |
| [Physics 3D](#physics-3d) | `BoxCollider3D`, `SphereCollider3D`, `CapsuleCollider3D`, `MeshCollider3D`, `Rigidbody3D`, `CharacterController3D`, `TriggerVolume3D`, `PhysicsMaterial3D`, `DistanceJoint3D`, `HingeJoint3D`, `SpringJoint3D`, `Collision` |
| [Animation](#animation) | `Animator`, `SpriteAnimator`, `AnimationEventReceiver`, `AnimationEventVfx`, `SpriteAnimationEventReceiver`, `SpriteAnimationEventVfx`, `AnimationHitbox2D`, `AttachmentSocket`, `Character3DAnimFsm`, `Sprite2DCharacterAnimFsm` |
| [Input](#input) | `InputActionMap`, `PlayerInput` |
| [AI](#ai) | `AiAgent`, `NavMeshAgent`, `GridNavAgent2D`, `GridPathFollower2D`, `GridNavTarget2D`, `PatrolPath`, `PerceptionSensor` |
| [Audio](#audio) | `SoundCue`, `AudioListener`, `AmbientZone` |
| [UI](#ui) | `UiCanvas` |
| [World](#world) | `SceneSpatialPolicy`, `TimeOfDayDriver`, `SpawnPoint`, `SpawnPoint2D`, `GltfSceneSource`, `GltfInstanceNode` |
| [Gameplay](#gameplay) | `Health`, `Damageable`, `DamageZone2D`, `Interactable`, `Pickup`, `GameplayTeam`, `GameplayInventoryCollector`, `GameState`, `GameFlowTrigger` |

---

## Update priorities

| Priority | Constant / note | Components |
|----------|-----------------|------------|
| 0 | default | Most components; `ParticleEmitterComponent`, `GameStateComponent` |
| 50 | — | `PlayerInputComponent`, `BillboardComponent` |
| 125 | — | `GridPathFollower2DComponent` |
| 100 | `ComponentUpdatePriority::AnimationDriver` | `Character3DAnimFsmComponent`, `Sprite2DCharacterAnimFsmComponent` |
| 200 | `ComponentUpdatePriority::AnimatorPlayback` | `AnimatorComponent`, `SpriteAnimatorComponent` |
| 210 | — | `AnimationEventReceiverComponent` |
| 215 | — | `SpriteAnimationEventReceiverComponent`, `AnimationHitbox2DComponent` |
| 220 | — | `Projectile2DComponent` |
| 250 | — | `AttachmentSocketComponent` |
| 290 | — | `ParallaxLayerComponent` |
| 295 | — | `ScreenShakeComponent`, `SpringArm3DComponent` |
| 300 | — | `Camera2DRigComponent`, `CameraFollow3DComponent` |

**Rule of thumb:** add animation **drivers** (FSM) before **playback** (`Animator` / `SpriteAnimator`) on the same `GameObject`.

---

## Signals (`afire/ecs/Signal.hpp`)

| `SignalId` | Payload | Emitted by |
|------------|---------|------------|
| `TransformChanged` | — | `TransformComponent` on TRS change |
| `MeshDirty` | — | mesh/material paths |
| `CollisionBoundsDirty` | — | `CollisionComponent` |
| `Physics2DTriggerOverlap` | `ptr` = other `GameObject*`, `a` = id, `b` = static index | `PhysicsWorld2D` (legacy collider triggers) |
| `Physics2DTriggerEnter` / `Stay` / `Exit` | `ptr` = other `GameObject*`, `a` = id | `TriggerVolume2DComponent` |
| `Physics3DTriggerEnter` / `Exit` | `ptr` = other `GameObject*`, `a` = id | `TriggerVolumeWorld3D` |
| `AnimationEvent` | `ptr` = event name C-string, `a` = clip index | `AnimationEventReceiverComponent` |
| `SpriteAnimationEvent` | `ptr` = event name, `a` = clip index, `b` = time in clip | `SpriteAnimationEventReceiverComponent` |
| `InputActionTriggered` | `ptr` = action name, `a` = `InputActionPhase` | `PlayerInputComponent` |
| `GameStateChanged` | `ptr` = owner `GameObject*`, `a` = new state, `b` = previous state | `GameStateComponent` |
| `DamageApplied` | `ptr` = `DamageSignalPayload*` (sync only) | `HealthComponent` |
| `Died` | `ptr` = instigator `GameObject*` or null | `HealthComponent` |
| `ItemCollected` | `ptr` = `GameplayItemCollectedPayload*` (sync only) | `GameplayInventoryCollectorComponent` |
| `UserBase + n` | custom | your gameplay code |

```cpp
void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override {
    if (id == SignalId::Physics2DTriggerEnter) {
        GameObject* other = static_cast<GameObject*>(payload.ptr);
        (void)other;
    }
    if (id == SignalId::SpriteAnimationEvent) {
        const char* name = static_cast<const char*>(payload.ptr);
        (void)name;
    }
    if (id == SignalId::InputActionTriggered) {
        const char* action = static_cast<const char*>(payload.ptr);
        const auto phase = static_cast<InputActionPhase>(payload.a);
        (void)action;
        (void)phase;
    }
    if (id == SignalId::GameStateChanged) {
        const auto next = static_cast<GameFlowState>(payload.a);
        (void)next;
    }
    if (id == SignalId::DamageApplied) {
        const auto* dmg = static_cast<const DamageSignalPayload*>(payload.ptr);
        (void)dmg;
    }
}
```

---

## Core

### `TransformComponent`

**Header:** `afire/ecs/components/core/TransformComponent.hpp`  
**Kind:** `ComponentKind::Transform`  
**Consumed by:** Everything that needs pose (render, physics, audio, cameras).

Local translation / rotation / quaternion scale. Parent chain composes `GameObject::GetWorldMatrix()`.

```cpp
GameObject* player = world.CreateGameObject();
auto* tr = player->AddComponent<TransformComponent>();
tr->SetTranslation({0.0F, 1.0F, 0.0F});
tr->SetUniformScale(1.5F);
tr->SetRotation(Quaternion::FromAxisAngle(Vector3::UnitY, 0.5F));
```

---

## Rendering

### `MeshComponent`

**Kind:** `Mesh` · **Consumed by:** `world.Rendering().SubmitLit`

Static triangle mesh + optional `SceneMeshSlot` (GroundPlane, SkyBox, Custom, …).

```cpp
SharedPtr<Mesh> cube = world.Assets().LoadMesh("assets/models/cube.obj");
auto* mesh = go->AddComponent<MeshComponent>(cube, SceneMeshSlot::Custom, Vector3::One);
mesh->SetAlbedo({0.8F, 0.2F, 0.2F});
```

### `MaterialComponent`

**Kind:** `Material` · **Consumed by:** Scene submit (PBR / toon, transparency partition)

```cpp
SharedPtr<Texture2D> albedo = world.Assets().LoadTexture("assets/brick.png");
go->AddComponent<MaterialComponent>(albedo, Vector3::One);
auto* mat = go->GetComponent<MaterialComponent>();
mat->SetMetallic(0.1F);
mat->SetRoughness(0.7F);
mat->SetNormalTexture(normalMap);
mat->SetMetallicRoughnessTexture(ormMap);
mat->SetOpacity(0.85F);  // → transparent pass
mat->SetShadowParticipation(Afire::SceneShadowParticipation::ReceiveOnly());
// or: mat->SetShadowCastOverride(false);
```

Shadow participation defaults come from `SceneRenderParams::shadowsCastByDefault` / `shadowsReceiveByDefault`. Overrides and built-in rules are documented in [Shadows](../3-3d-graphics/04-shadows.md).

### `MultiMaterialComponent`

**Kind:** `Unknown` (serialization pending) · **Sibling:** `MeshComponent` on multi-material glTF meshes

Per-submesh material slots indexed by `MeshSubmesh::materialIndex`. Populated from a loaded glTF asset:

```cpp
GltfAsset asset = world.Assets().LoadGltf("assets/models/Building.glb");
go->AddComponent<MeshComponent>(asset.mesh, SceneMeshSlot::Custom, Vector3::One);
auto* multi = go->AddComponent<MultiMaterialComponent>();
multi->PopulateFromGltfAsset(asset);
// Scene submit reads slots when partitioning draws per submesh.
```

### `SkinnedMeshComponent` + `AnimatorComponent`

**Kinds:** `SkinnedMesh`, `Animator` · **Consumed by:** Scene submit (joint palette)

```cpp
SkinnedGltfAsset fox = world.Assets().LoadSkinnedGltf("assets/Fox.glb");
go->AddComponent<SkinnedMeshComponent>(fox.mesh);
go->AddComponent<MaterialComponent>(fox.baseColorTexture);
auto* anim = go->AddComponent<AnimatorComponent>(fox.skeleton, 0, 1.0F);
anim->SetLoopMode(AnimLoopMode::Loop);
anim->SetClipIndexWithCrossfade(1, 0.25F);
```

### `SpriteComponent`

**Kind:** `Sprite` · **Consumed by:** Sprite pass in `SceneRenderParams`

```cpp
SharedPtr<Texture2D> sheet = world.Assets().LoadTexture("assets/hero.png");
auto* sprite = go->AddComponent<SpriteComponent>(sheet, Vector4{1,1,1,1}, Vector4{0,0,1,1}, 10);
sprite->SetSortOrder(5);  // higher draws on top within layer
```

### `SpriteLighting2DComponent`

**Kind:** `SpriteLighting2D` · **Sibling:** `SpriteComponent`

```cpp
go->AddComponent<SpriteLighting2DComponent>(SpriteLighting2DMode::NormalMapped, 1.0F, 0.0F);
```

### `SpriteAnimatorComponent`

**Kind:** `SpriteAnimator` · **Priority:** 200 · **Sibling:** `SpriteComponent`

```cpp
auto* sa = go->AddComponent<SpriteAnimatorComponent>();
sa->SetUniformGrid(4, 4);
SpriteAnimationClip idle{};
idle.firstFrame = 0;
idle.frameCount = 4;
idle.framesPerSecond = 8.0F;
sa->AddClip(idle);
sa->SetClipIndex(0);
```

### `TilemapComponent`

**Kind:** `Tilemap` · **Consumed by:** Tilemap pass · **Guide:** [Tilemaps](../2-2d-graphics/03-tilemaps.md)

Multi-layer grid; each `TilemapLayer` holds `TileCell` data. Rendering uses `Tileset` atlas layout (including Tiled margin/spacing when set).

```cpp
SharedPtr<Tileset> set = CreateTilesetFromAtlas(atlas, 12, 11);
auto* tm = go->AddComponent<TilemapComponent>(set, 32, 20, 1.0F, 0);
static_cast<void>(tm->AddLayer("Dungeon"));
tm->SetPaintTile(0, x, y, floorPaintId);
tm->BakeGameplayGrid(grid, TilemapGameplayWalkRule::DefinitionAndFlags);
```

### `TilemapCollider2DComponent`

**Kind:** `TilemapCollider2D` · **Sibling:** `TilemapComponent` · **Consumed by:** `PhysicsWorld2D`

Bakes static colliders from `TileDefinition` on layers with `contributeCollision`.

```cpp
auto* tc = go->AddComponent<TilemapCollider2DComponent>();
tc->SetCategoryBits(1u << 1);
tc->SetMaskBits(0xFFFF);
```

---

## Tilemap

### `TilemapGameplayGridComponent`

**Kind:** `TilemapGameplayGrid` · **Sibling:** `TilemapComponent`

Caches a walkability grid and `TilemapGridFrame` for pathfinding / gameplay queries.

```cpp
auto* grid = go->AddComponent<TilemapGameplayGridComponent>();
grid->SetWalkRule(TilemapGameplayWalkRule::DefinitionAndFlags);
grid->SetAutoRebake(true);
grid->RebakeIfNeeded(*go);
```

### `TilemapMapSourceComponent`

**Kind:** `TilemapMapSource` · **Sibling:** `TilemapComponent`

Imports `.tmx` or `.afiremap` via `ImportNow`, optional hot reload. Sets `pixelsPerWorldUnit` on `TilemapDocumentApplyOptions`.

```cpp
auto* source = go->AddComponent<TilemapMapSourceComponent>();
source->SetTmxPath("sprites/kenney_tiny-dungeon/Tiled/sampleMap.tmx");
source->SetPixelsPerWorldUnit(16.0F);
source->ImportNow(*go, world);
```

### `TilemapAutotileComponent` / `TilemapTileAnimatorComponent`

**Kinds:** `TilemapAutotile`, `TilemapTileAnimator` · **Sibling:** `TilemapComponent`

Autotile rebuild from painted terrain groups; global time for tile animation clips on the tileset.

### `TilemapObjectLayerComponent` / `TilemapObjectSpawnComponent` / `TilemapObjectGizmoComponent`

**Kinds:** `TilemapObjectLayer`, `TilemapObjectSpawn`, `TilemapObjectGizmo`

Tiled-style markers (cell + offset), registry-based spawning (`TilemapObjectSpawnRegistry`), and debug gizmo sprites.

---

### `SkyComponent`

**Kind:** `Sky` · **Siblings:** `MeshComponent` (sky mesh), `TransformComponent`

```cpp
go->AddComponent<MeshComponent>(skyBoxMesh, SceneMeshSlot::Custom);
go->AddComponent<SkyComponent>(SceneSkyMode::Box);
```

### `TerrainComponent`

**Kind:** `Terrain` · **Consumed by:** Mesh rebuild + raycast

```cpp
TerrainGeneratorSettings settings{};
settings.subdivX = 128;
settings.subdivZ = 128;
settings.halfExtentX = 56.0F;
settings.halfExtentZ = 56.0F;
settings.heightScale = 14.0F;
settings.noiseScale = 0.055F;
go->AddComponent<TerrainComponent>(settings, Vector3{0.4F, 0.55F, 0.35F});
go->AddComponent<MaterialComponent>(grassTex);
```

### `WaterBodyComponent`

**Kind:** `WaterBody` · **Consumed by:** dedicated water pass (`SceneRenderParams::waterDraws`)

```cpp
#include "afire/ecs/components/water/WaterBodyComponent.hpp"

WaterSurfaceMeshSettings mesh{};
mesh.SetTileHalfExtent(64.0F);
go->AddComponent<WaterBodyComponent>(
        WaterBodyMode::FiniteLake,
        0.0F,
        WaterBodyExtent::MakeRectangle(48.0F, 48.0F),
        WaterWavePresetId::CalmLake,
        mesh,
        Vector3{0.12F, 0.45F, 0.62F});
WaterBodyComponent* water = go->GetComponent<WaterBodyComponent>();
water->SetAbsorption(0.08F);
water->SetFoamStrength(0.85F);
water->RegenerateSurface(*go);
```

Wave parameters resolve from `assets/water/<preset>.afirewater` when available. See [Terrain and Sky](../3-3d-graphics/06-terrain-and-sky.md#water-bodies-waterbodycomponent).

### `ParticleEmitterComponent`

**Kind:** `ParticleEmitter` · **Consumed by:** `OnUpdate` + `SceneRenderParams::particles`

```cpp
auto* pe = go->AddComponent<ParticleEmitterComponent>();
pe->SetEmitterEnabled(true);
pe->SetMaxParticles(256);
pe->SetEmissionRate(40.0F);
pe->SetStartEndColor({1.0F, 0.6F, 0.1F, 1.0F}, {0.85F, 0.05F, 0.0F, 0.0F});
pe->SetGravity({0.0F, -4.0F, 0.0F});
```

### `BillboardComponent`

**Kind:** `Billboard` · **Priority:** 50 · **Consumed by:** `OnUpdate` (rotates transform)

```cpp
go->AddComponent<SpriteComponent>(iconTex);
go->AddComponent<BillboardComponent>();  // default: full camera facing
// YAxisLocked for trees / pickups in 3D:
auto* bb = go->AddComponent<BillboardComponent>();
bb->SetMode(BillboardMode::YAxisLocked);
```

### `DecalProjectorComponent`

**Kind:** `DecalProjector` · **Consumed by:** `SceneRenderParams::decals` (data path; GPU decal pass optional)

```cpp
auto* decal = go->AddComponent<DecalProjectorComponent>();
decal->SetTexture(bulletHoleTex);
decal->SetSize({0.4F, 0.4F, 0.2F});
decal->SetOpacity(0.9F);
```

### `FogVolumeComponent`

**Kind:** `FogVolume` · **Consumed by:** `ApplyRegionalRenderVolumes` → `SceneRenderParams` (data path; GPU fog optional)

Oriented box or sphere volume. When the camera is inside, overrides `fogEnabled`, `fogColor`, `fogDensity`, `fogStart`, `fogEnd`. Higher `priority` wins overlaps.

```cpp
auto* fog = cave->AddComponent<FogVolumeComponent>();
fog->SetShape(VolumeShape::Box);
fog->SetHalfExtents({12.0F, 6.0F, 12.0F});
fog->SetFogColor({0.55F, 0.58F, 0.62F});
fog->SetFogDensity(0.035F);
fog->SetPriority(5);
```

### `PostProcessVolumeComponent`

**Kind:** `PostProcessVolume` · **Consumed by:** `ApplyRegionalRenderVolumes`

Regional overrides for SSAO, exposure, and ambient scale when the camera is inside the volume.

```cpp
auto* pp = interior->AddComponent<PostProcessVolumeComponent>();
pp->SetSsaoEnabled(false);
pp->SetExposure(1.15F);
pp->SetAmbientScale(0.85F);
pp->SetPriority(2);
```

### `TextOverlayComponent`

**Kind:** `TextOverlay` · **Consumed by:** Screen UI pass

```cpp
world.SetUiFont(font);
auto* hud = hudGo->AddComponent<TextOverlayComponent>();
hud->SetText("HP: 100");
hud->SetScreenPosition({24.0F, 24.0F});
hud->SetFontSizePixels(18.0F);
```

### `BlendModeComponent` / `RenderLayerComponent` / `SortingGroupComponent`

```cpp
// Per-sprite blend (sprite or tilemap sibling required)
go->AddComponent<BlendModeComponent>(SceneBlendMode::Additive);

// Named layer from RenderLayerRegistry
go->AddComponent<RenderLayerComponent>("Characters", 10);

// Batch sort for subtree (descendant sprites/tilemaps)
parent->AddComponent<SortingGroupComponent>(100);
```

### `ParallaxLayerComponent`

**Kind:** `ParallaxLayer` · **Priority:** 290 · **Sibling:** `SpriteComponent` or `TransformComponent`  
**Consumed by:** `OnUpdate` — writes owner transform from camera delta

Scrolls a distant layer slower than the active camera. Point `SetCameraReference` at the camera rig object (the same `GameObject` that owns `Camera2DRigComponent`). On attach, the component captures the owner's current translation as **rest offset** relative to a configurable world anchor.

**Design:** Strategy via `ParallaxDriftMode` for optional procedural sway (clouds). Runs before `ScreenShakeComponent` (295) and `Camera2DRigComponent` (300) so shake applies to the final view, not the parallax math.

```cpp
#include "afire/ecs/components/rendering/ParallaxLayerComponent.hpp"

bgSky->AddComponent<SpriteComponent>(skyTex, ...);
auto* parallax = bgSky->AddComponent<ParallaxLayerComponent>();
parallax->SetFactorX(0.04F);           // 4% of camera X movement
parallax->SetFactorY(0.0F);            // horizontal-only (default axis mode)
parallax->SetAnchorWorld({20.0F, 0.0F, 0.0F});

// After camera exists:
parallax->SetCameraReference(mainCameraGo);

// Slow cloud sway layered on parallax:
parallax->SetDriftMode(ParallaxDriftMode::SineHorizontal);
parallax->SetDriftAmplitude(0.35F);
parallax->SetDriftFrequencyHz(0.22F);
```

| API | Meaning |
|-----|---------|
| `SetFactorX` / `SetFactorY` | How much of camera delta is applied (0 = fixed, 1 = moves with camera) |
| `SetAxisMode` | `Horizontal` (default) or `Both` |
| `SetRestOffset` | Override captured rest pose (world units from anchor) |
| `SetAnchorWorld` | Reference point; parallax delta = camera position − anchor |

See `Platformer2DDemo::SpawnBackgroundLayers` and `WireParallaxLayers` for a full multi-layer setup.

---

## Lighting

### `DirectionalLightComponent`

**Kind:** `DirectionalLight` · **Consumed by:** `world.Rendering().FillLit`

Light direction = owner transform **local +Z** in world space.

```cpp
auto* sun = sunGo->AddComponent<DirectionalLightComponent>(Vector3{1,0.97,0.9}, 1.2F);
sunGo->AddComponent<TransformComponent>()->SetRotation(
    Quaternion::FromAxisAngle(Vector3::UnitX, -0.6F));
```

### `PointLightComponent` / `SpotLightComponent`

```cpp
go->AddComponent<PointLightComponent>(Vector3::One, 4.0F, 12.0F);

auto* spot = go->AddComponent<SpotLightComponent>(Vector3::One, 6.0F, 15.0F, 25.0F, 40.0F);
// Cone axis = local −Z in world space
```

---

## Camera

### `CameraComponent` (3D)

**Kind:** `Camera` · **Consumed by:** `TryResolveMainCamera`, scene submit

```cpp
auto* cam = cameraGo->AddComponent<CameraComponent>();
cam->SetProjectionMode(CameraProjectionMode::Perspective);
cam->SetFovYDegrees(72.0F);
cam->SetNearPlane(0.1F);
cam->SetFarPlane(500.0F);
cam->SetPriority(10);  // higher wins as "main" camera
```

### `Camera2DComponent` + `Camera2DRigComponent`

```cpp
auto* cam2d = cameraGo->AddComponent<Camera2DComponent>();
cam2d->SetHalfExtentY(6.0F);

auto* rig = cameraGo->AddComponent<Camera2DRigComponent>();
rig->SetMode(Camera2DRigMode::FollowTarget);
rig->SetTarget(player);
rig->SetFollowSmoothRate(7.5F);
rig->SetLookAheadScale(0.15F);
```

`Camera2DRigComponent::OnUpdate` reads `ScreenShakeComponent::GetOffset()` on the same object and adds it to the final camera translation. Attach shake to the camera rig, not to parallax layers.

### `CameraBounds2DComponent`

**Kind:** `CameraBounds2D` · **Consumed by:** `TryResolveCameraBounds2DForTarget` inside `Camera2DRigComponent` when `useBounds` or `BoundedFollow` is active.

Place axis-aligned volumes in the level; when the rig follow target lies inside a volume, that volume's min/max override the rig's `boundsMin` / `boundsMax` for the frame (highest `priority` wins).

```cpp
#include "afire/ecs/components/camera/CameraBounds2DComponent.hpp"

auto* room = zoneGo->AddComponent<CameraBounds2DComponent>();
room->SetHalfExtents({24.0F, 14.0F});
room->SetPriority(1);
```

### `ScreenShakeComponent`

**Kind:** `ScreenShake` · **Priority:** 295 · **Sibling:** `Camera2DRigComponent` on same object  
**Design:** Composite pattern — multiple `CameraShakeImpulse` instances sum each frame; optional **trauma** accumulator for sustained rumble.

```cpp
#include "afire/ecs/components/camera/ScreenShakeComponent.hpp"

auto* shake = cameraGo->AddComponent<ScreenShakeComponent>();

// Directional burst (world-unit peak offset, duration, frequency Hz):
shake->AddImpulse({0.18F, -0.12F}, 0.25F, 30.0F);

// Trauma-based shake (0..1 energy, decays over time):
shake->AddTrauma(0.45F);

// Read offset (applied automatically by Camera2DRigComponent):
const Vector2& offset = shake->GetOffset();
```

Typical triggers: player hurt (`AddImpulse` on damage), explosions, goal reached. Call `Clear()` to reset impulses and trauma instantly.

### `SpringArm3DComponent` + `CameraFollow3DComponent`

Third-person orbit (runs at priorities 295 / 300).

```cpp
GameObject* rig = world.CreateGameObject();
GameObject* camObj = world.CreateGameObject();
world.SetParent(camObj, rig);

rig->AddComponent<TransformComponent>();
auto* arm = camObj->AddComponent<SpringArm3DComponent>();
arm->SetPivotTarget(player);
arm->SetSocketOffset({0.0F, 1.5F, 0.0F});
arm->SetArmLength(4.5F);
arm->SetYawRadians(0.0F);
arm->SetPitchRadians(-0.3F);

camObj->AddComponent<CameraComponent>();
auto* follow = camObj->AddComponent<CameraFollow3DComponent>();
follow->SetTarget(player);
follow->SetTargetOffset({0.0F, 1.6F, 0.0F});
follow->SetLookAtTarget(true);
```

---

## Physics 2D

Call each frame from `OnUpdate` (after gameplay input, before render):

```cpp
#include "afire/physics/PhysicsSubsystem.hpp"

PhysicsSubsystem physics;  // member on your Game class
physics.Simulate2D(world, timing);
```

### `Rigidbody2DComponent`

```cpp
auto* rb = go->AddComponent<Rigidbody2DComponent>(RigidbodyBodyType2D::Dynamic, 1.0F);
rb->SetVelocity({3.0F, 0.0F});
```

### `BoxCollider2DComponent` / `CircleCollider2DComponent`

```cpp
auto* box = go->AddComponent<BoxCollider2DComponent>(Vector2{0.5F, 0.5F});
box->SetCategoryBits(1u << 0);
box->SetMaskBits(0xFFFF);
box->SetIsTrigger(false);

// On same dynamic body, circle wins over box if both exist:
go->AddComponent<CircleCollider2DComponent>(0.45F);
```

### `PolygonCollider2DComponent`

**Static only** (no dynamic rigidbody, or static/kinematic body). Convex, max **16** vertices.

```cpp
Array<Vector2> verts;
verts.PushBack({-1.0F, 0.0F});
verts.PushBack({1.0F, 0.0F});
verts.PushBack({0.0F, 1.5F});
auto* poly = ramp->AddComponent<PolygonCollider2DComponent>();
poly->SetVertices(verts);
poly->SetCategoryBits(1u << 1);
```

### `PhysicsMaterial2DComponent`

**Kind:** `PhysicsMaterial2D` · **Sibling:** static 2D collider on same object · **Consumed by:** static broad-phase bake + contact restitution

```cpp
ice->AddComponent<BoxCollider2DComponent>(Vector2{4.0F, 0.1F});
ice->AddComponent<PhysicsMaterial2DComponent>(0.15F, 0.35F);  // friction, restitution
```

### `DistanceJoint2DComponent` / `HingeJoint2DComponent`

**Consumed by:** `PhysicsWorld2D` when `PhysicsWorld2DSettings::jointIterations > 0` (default **4**)

```cpp
PhysicsWorld2DSettings settings{};
settings.jointIterations = 6;

chainA->AddComponent<Rigidbody2DComponent>();
chainB->AddComponent<Rigidbody2DComponent>();
chainA->AddComponent<DistanceJoint2DComponent>(chainB, 1.2F);

// Pin two bodies at local anchor offsets:
hingeA->AddComponent<HingeJoint2DComponent>(hingeB);
auto* hj = hingeA->GetComponent<HingeJoint2DComponent>();
hj->SetLocalAnchorA({0.0F, 0.5F});
hj->SetLocalAnchorB({0.0F, -0.5F});
```

### `CharacterController2DComponent`

**Kind:** `CharacterController2D` · **Siblings:** `Rigidbody2DComponent` + `BoxCollider2DComponent` (or circle)  
**Consumed by:** `PhysicsSubsystem::Simulate2D` → `SimulateCharacterControllers2D`

Platformer motor with coyote time, jump buffer, ground snap, slope limit, and one-way platform drop-through. Set horizontal intent and optional jump **before** `Simulate2D`.

```cpp
#include "afire/ecs/components/physics/2d/CharacterController2DComponent.hpp"

auto* rb = player->AddComponent<Rigidbody2DComponent>(RigidbodyBodyType2D::Dynamic, 1.0F);
player->AddComponent<BoxCollider2DComponent>();
auto* cc = player->AddComponent<CharacterController2DComponent>();
cc->SetMoveSpeed(11.0F);
cc->SetJumpSpeed(13.2F);
cc->SetCoyoteTimeSeconds(0.12F);
cc->SetJumpBufferSeconds(0.1F);

// Each frame, after PlayerInputComponent (or manual input):
cc->SetMoveInputX(playerInput->GetActionAxis1D("MoveX"));
if (playerInput->WasActionPressedThisFrame("Jump")) {
    cc->RequestJump();
}
if (playerInput->IsActionPressed("Drop")) {
    cc->SetDropThroughOneWay(true);  // cleared after one prepare step
}
physics.Simulate2D(world, timing);

// Land feedback:
if (cc->IsGrounded() && !cc->WasGroundedLastFrame()) {
    // spawn dust VFX
}
```

Pair with `PlayerInputComponent` (priority 50) so semantic actions are ready before the controller reads them.

### `OneWayPlatform2DComponent`

**Kind:** `OneWayPlatform2D` · **Sibling:** static `BoxCollider2DComponent`

Marker on platform colliders. The character controller treats the surface as pass-through from below unless landing from above (or drop-through is not requested).

```cpp
platform->AddComponent<BoxCollider2DComponent>(Vector2{4.0F, 0.15F});
platform->AddComponent<Rigidbody2DComponent>(RigidbodyBodyType2D::Static, 0.0F);
platform->AddComponent<OneWayPlatform2DComponent>();
```

### `TriggerVolume2DComponent`

**Kind:** `TriggerVolume2D` · **Consumed by:** `SimulateTriggerVolumes2D` (called inside `Simulate2D`)

Non-blocking overlap volume with enter/stay/exit callbacks and sibling signals. Prefer this over `SetIsTrigger(true)` on solid colliders when you want dedicated gameplay volumes (goals, pickups, hazards).

```cpp
#include "afire/ecs/components/physics/2d/TriggerVolume2DComponent.hpp"

auto* trig = zone->AddComponent<TriggerVolume2DComponent>(
    TriggerVolume2DShape::Box,
    Vector2{1.5F, 2.0F},   // half extents (box) or ignored for circle + SetRadius
    Vector2::Zero);        // local offset
trig->SetFilterTag("player");  // optional: only detect tagged objects
trig->SetOnEnter([](GameObject& other) { (void)other; });

// Circle gem pickup:
gem->AddComponent<TriggerVolume2DComponent>(TriggerVolume2DShape::Circle);
auto* circle = gem->GetComponent<TriggerVolume2DComponent>();
circle->SetRadius(0.45F);
```

Signals (`Physics2DTriggerEnter` / `Stay` / `Exit`) are delivered to **sibling** components on the same `GameObject`. Pair with `PickupComponent` or `GameFlowTriggerComponent` instead of wiring lambdas in demo code when possible.

### `Hurtbox2DComponent`

**Kind:** `Hurtbox2D` · **Priority:** 40 · **Sibling:** auto-configured `CircleCollider2D` or `BoxCollider2D` (trigger)

Passive damage receiver for query-based weapons. Syncs layer bits to a trigger collider and optional post-hit invulnerability (`NotifyDamageReceived` via `TryApplyCombatDamage2D`).

```cpp
#include "afire/ecs/components/physics/2d/Hurtbox2DComponent.hpp"

auto* hurt = enemy->AddComponent<Hurtbox2DComponent>();
hurt->SetShape(Hurtbox2DShape::Circle);
hurt->SetRadius(0.68F);
hurt->SetCategoryBits(1u << 4);  // hurtbox layer
hurt->SetInvulnerabilitySeconds(0.15F);
enemy->AddComponent<Rigidbody2DComponent>(RigidbodyBodyType2D::Static, 0.0F);
enemy->AddComponent<HealthComponent>(3.0F);
```

### `Projectile2DComponent`

**Kind:** `Projectile2D` · **Priority:** 220 · **Damage path:** `TryApplyCombatDamage2D`

Kinematic projectile with circle/box overlap queries each frame. Deactivate for pools; `destroyOwnerOnDeactivate` queues destroy via `DestroyGameObjectAtEndOfFrame` (flushed at the end of `PhysicsSubsystem::Simulate2D`).

```cpp
#include "afire/ecs/components/physics/2d/Projectile2DComponent.hpp"

auto* shot = bulletGo->AddComponent<Projectile2DComponent>();
shot->SetRadius(0.05F);
shot->SetDamage(1.0F);
shot->SetTargetFilter(meleeStyleFilter);  // queryCategory + mask vs hurtbox layer
shot->SetBlockOnSolidHit(true);
shot->SetDestroyOwnerOnDeactivate(false);
shot->Activate({originX, originY}, {speedX, speedY}, player);
```

### `DamageZone2DComponent`

**Kind:** `DamageZone2D` · **Priority:** 215 · **Damage path:** `TryApplyCombatDamage2D`

Axis-aligned or circular hazard volume. Overlap-queries each frame (`damagePerSecond * dt`) using the same filter model as projectiles. Optional trigger collider sync for editor visibility.

```cpp
#include "afire/ecs/components/gameplay/DamageZone2DComponent.hpp"

auto* lava = hazard->AddComponent<DamageZone2DComponent>();
lava->SetHalfExtents({4.0F, 1.0F});
lava->SetDamagePerSecond(25.0F);
lava->SetTargetFilter(hurtboxQueryFilter);
```

### Layer filter

```
collide = (maskA & categoryB) && (maskB & categoryA)
```

---

## Physics 3D

```cpp
physics.SimulateAll3D(world, timing);
// or step individually:
physics.Simulate3D(world, timing);
physics.SimulateCharacterControllers3D(world, timing);
physics.SimulateTriggerVolumes3D(world, timing);
```

### `Rigidbody3DComponent` + `SphereCollider3DComponent`

```cpp
go->AddComponent<Rigidbody3DComponent>(RigidbodyBodyType3D::Dynamic, 1.0F);
go->AddComponent<SphereCollider3DComponent>(0.5F);
go->AddComponent<PhysicsMaterial3DComponent>(0.5F, 0.4F, 0.3F);
```

### `CapsuleCollider3DComponent`

Static when body is not dynamic; dynamic with `Rigidbody3DComponent`.

```cpp
go->AddComponent<CapsuleCollider3DComponent>(0.35F, 1.8F, CapsuleCollider3DComponent::Axis::Y);
```

### `MeshCollider3DComponent`

**Kind:** `MeshCollider3D` · **Sibling:** `MeshComponent` · **Static only** (non-dynamic rigidbody)

World AABB baked from mesh vertices each broad-phase rebuild — useful for imported glTF level geometry.

```cpp
level->AddComponent<MeshComponent>(levelMesh, SceneMeshSlot::Custom, Vector3::One);
level->AddComponent<MeshCollider3DComponent>();
```

### `CharacterController3DComponent`

Kinematic motor — **do not** add `Rigidbody3DComponent` on the same object.

```cpp
auto* cc = player->AddComponent<CharacterController3DComponent>(0.4F, Vector3{0,0.9F,0});
cc->SetMoveInput({inputX, 0.0F, inputZ});
// After SimulateCharacterControllers3D:
const bool grounded = cc->IsGrounded();
```

### `TriggerVolume3DComponent`

```cpp
auto* trig = zone->AddComponent<TriggerVolume3DComponent>(
    TriggerVolume3DShape::Box, Vector3{2,2,2});
trig->SetOnEnter([](GameObject& other) { (void)other; });
trig->SetOnExit([](GameObject& other) { (void)other; });
```

### `DistanceJoint3DComponent`

Requires `jointIterations > 0` in `PhysicsWorld3DSettings`. Both ends need `SphereCollider3DComponent`.

```cpp
PhysicsWorld3DSettings settings{};
settings.jointIterations = 8;

ballA->AddComponent<DistanceJoint3DComponent>(ballB, 2.5F);
auto* joint = ballA->GetComponent<DistanceJoint3DComponent>();
joint->SetStiffness(0.9F);
```

### `HingeJoint3DComponent` / `SpringJoint3DComponent`

**Hinge:** soft pin at local anchor offsets (revolute-style position lock).  
**Spring:** velocity spring-damper along the line between sphere centers.

```cpp
doorA->AddComponent<HingeJoint3DComponent>(doorB);
auto* hinge = doorA->GetComponent<HingeJoint3DComponent>();
hinge->SetLocalAnchorA({0.0F, 1.0F, 0.0F});
hinge->SetLocalAnchorB({0.0F, 1.0F, 0.0F});

pendulum->AddComponent<SpringJoint3DComponent>(anchor, 3.0F);
auto* spring = pendulum->GetComponent<SpringJoint3DComponent>();
spring->SetSpringStiffness(55.0F);
spring->SetDamping(5.0F);
```

### `CollisionComponent` (legacy sphere)

Simple world-space sphere bounds; used by some probe paths.

```cpp
go->AddComponent<CollisionComponent>(0.5F, Vector3::Zero);
```

---

## Animation

### `Character3DAnimFsmComponent`

**Priority:** 100 (`ComponentUpdatePriority::AnimationDriver`) · **Sibling:** `AnimatorComponent` (200) on the same object.

Tick order is enforced by `GameObject` stable-sort on `UpdatePriority` — component add order does not matter.

```cpp
auto* fsm = go->AddComponent<Character3DAnimFsmComponent>();
go->AddComponent<AnimatorComponent>(skeleton, walkClip, 1.0F);
fsm->ConfigureLocomotionFromSkeleton(*skeleton, walkClip);
fsm->SetWalkSpeedThreshold(0.35F);
fsm->SetRunSpeedThreshold(2.5F);
fsm->SetLocomotionBlendEnabled(true);
fsm->SetLocomotionAnalogSpeed(speedMetersPerSecond);  // or SetLocomotionInput(moving, sprint)
fsm->SetCombatClips(attackClip, hurtClip, staggerClip, deathClip);
fsm->SetCombatBlackboardIntSlot(kAiBlackboardIntCharacter3DCombatCommand);
fsm->RequestAttack();
fsm->RequestHurt();
fsm->RequestStagger();
fsm->RequestDeath();
```

**Locomotion sources** (first match wins each frame): `SetLocomotionAnalogSpeed` → `SetLocomotionInput` → parent-chain `Rigidbody3D` / `CharacterController3D` velocity → world-position delta.

Default locomotion uses a **1D speed blend tree** (idle / walk / run). Disable with `SetLocomotionBlendEnabled(false)` for discrete clip switches.

### `AnimationEventReceiverComponent`

**Priority:** 210 · **Sibling:** `AnimatorComponent`

```cpp
auto* recv = go->AddComponent<AnimationEventReceiverComponent>();
recv->AddMarker(0, 0.35F, "Footstep");
recv->AddMarker(0, 0.72F, "Footstep");

class FootstepHandler final : public GameComponent {
public:
    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& p) override {
        if (id == SignalId::AnimationEvent) {
            // const char* name = static_cast<const char*>(p.ptr);
        }
    }
};
go->AddComponent<FootstepHandler>();
```

### `AttachmentSocketComponent`

**Priority:** 250 · Source needs `AnimatorComponent`.

```cpp
// On character:
go->AddComponent<AnimatorComponent>(skeleton, 0);

// On weapon child (or separate object):
auto* socket = go->AddComponent<AttachmentSocketComponent>();
socket->SetSourceObject(character);
socket->SetAttachedObject(swordObject);
socket->SetJointIndex(12);  // hand bone
socket->SetLocalOffset({0.05F, 0.0F, 0.1F});
```

### `Sprite2DCharacterAnimFsmComponent`

**Priority:** 100 · **Sibling:** `SpriteAnimatorComponent`

```cpp
go->AddComponent<Sprite2DCharacterAnimFsmComponent>();
go->AddComponent<SpriteAnimatorComponent>();
auto* fsm = go->GetComponent<Sprite2DCharacterAnimFsmComponent>();
fsm->RequestAttack();
fsm->RequestHurt();
```

### `SpriteAnimationEventReceiverComponent`

**Kind:** `SpriteAnimationEventReceiver` · **Priority:** 215 · **Sibling:** `SpriteAnimatorComponent`  
**Design:** Observer — watches sprite clip playback and fires `SignalId::SpriteAnimationEvent` when normalized-time markers are crossed.

Markers use **normalized time** (0..1 of clip duration), not frame indices. Reset when the clip loops or changes.

```cpp
#include "afire/ecs/components/animation/SpriteAnimationEventReceiverComponent.hpp"

auto* recv = go->AddComponent<SpriteAnimationEventReceiverComponent>();
recv->AddMarker(1, 0.25F, "Footstep");  // clip 1, 25% through
recv->AddMarker(1, 0.75F, "Footstep");

class FootstepSfx final : public GameComponent {
public:
    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& p) override {
        if (id == SignalId::SpriteAnimationEvent) {
            const char* name = static_cast<const char*>(p.ptr);
            if (std::strcmp(name, "Footstep") == 0) {
                owner.GetComponent<SoundCueComponent>()->Queue(footstepClip, 0.5F);
            }
        }
    }
};
go->AddComponent<FootstepSfx>();
```

### `SpriteAnimationEventVfxComponent`

**Kind:** `SpriteAnimationEventVfx` · **Sibling:** `SpriteAnimationEventReceiverComponent`  
**Design:** Strategy bindings — maps event names to `VfxLibrary` asset keys; queues one-shot VFX at owner world position on matching `SpriteAnimationEvent`.

```cpp
#include "afire/ecs/components/animation/SpriteAnimationEventVfxComponent.hpp"

auto* vfx = go->AddComponent<SpriteAnimationEventVfxComponent>();
vfx->AddBinding("Footstep", "dust_puff");
vfx->AddBinding("Land", "impact_ring");
vfx->SetWorldOffset({0.0F, -0.4F, 0.0F});
```

### `AnimationHitbox2DComponent`

**Kind:** `AnimationHitbox2D` · **Priority:** 215 · **Sibling:** `SpriteAnimatorComponent`  
**Consumed by:** `OnUpdate` during active hit window — runs `PhysicsQueryWorld2D` overlap (circle or arc) and applies damage via `DamageableComponent` on targets.

Frame-synced combat hitbox: active while the animator's **local frame** is in `[startFrame, endFrame]` for `clipIndex`. Only fires once per target per swing.

```cpp
#include "afire/ecs/components/animation/AnimationHitbox2DComponent.hpp"

auto* hitbox = player->AddComponent<AnimationHitbox2DComponent>();
hitbox->SetClipIndex(2U);           // attack clip
hitbox->SetStartLocalFrame(0U);
hitbox->SetEndLocalFrame(0U);
hitbox->SetShape(AnimationHitbox2DShape::Arc);
hitbox->SetRadius(1.1F);
hitbox->SetArcHalfAngleRadians(0.9F);
hitbox->SetLocalOffset({0.5F, 0.0F});  // offset from owner, flipped by facing sign
hitbox->SetDamagePerHit(10.0F);

PhysicsQueryFilter2D filter{};
filter.queryCategoryBits = 1u << 3;  // weapon layer
filter.queryMaskBits = 1u << 4;      // enemy hurtbox layer
filter.hitTriggers = true;
filter.hitSolids = false;
hitbox->SetQueryFilter(filter);
```

Facing follows owner transform X scale sign (negative scale = facing left). See [Queries](../5-physics/04-queries.md) for arc overlap details.

---

## Input

Semantic input separates **hardware bindings** (Flyweight config) from **runtime polling** (Command / Observer).

### `InputActionMapComponent`

**Kind:** `InputActionMap` · **Data-only** — no `OnUpdate`; consumed by `PlayerInputComponent` on the same entity.

```cpp
#include "afire/ecs/components/input/InputActionMapComponent.hpp"
#include "afire/input/InputActionTypes.hpp"

auto* map = player->AddComponent<InputActionMapComponent>();
map->BindAxis1D("MoveX", GLFW_KEY_A, GLFW_KEY_D, GLFW_KEY_LEFT, GLFW_KEY_RIGHT);
map->BindButton("Jump", GLFW_KEY_SPACE);
map->BindButton("Drop", GLFW_KEY_S, GLFW_KEY_DOWN);
map->BindButton("Attack", GLFW_KEY_J);

const InputActionDefinition* jump = map->FindAction("Jump");
```

| `InputActionType` | Binding API | Runtime query |
|-------------------|-------------|---------------|
| `Button` | `BindButton(name, primary, secondary=-1)` | `IsActionPressed`, `WasActionPressedThisFrame` |
| `Axis1D` | `BindAxis1D(name, neg, pos, secNeg=-1, secPos=-1)` | `GetActionAxis1D` (−1..1) |

### `PlayerInputComponent`

**Kind:** `PlayerInput` · **Priority:** 50 · **Sibling:** `InputActionMapComponent`  
Emits `SignalId::InputActionTriggered` on action edges (`InputActionPhase::Started` / `Canceled`).

```cpp
#include "afire/ecs/components/input/PlayerInputComponent.hpp"

auto* input = player->AddComponent<PlayerInputComponent>();
input->SetActionMap(map);

// After OnUpdate (or call Refresh early for custom order):
if (input->WasActionPressedThisFrame("Jump")) {
    controller->RequestJump();
}
const float moveX = input->GetActionAxis1D("MoveX");
controller->SetMoveInputX(moveX);

// Signal listener for UI prompts:
void OnSignal(GameObject& owner, SignalId id, const SignalPayload& p) override {
    if (id == SignalId::InputActionTriggered) {
        const char* action = static_cast<const char*>(p.ptr);
        const auto phase = static_cast<InputActionPhase>(p.a);
        (void)action;
        (void)phase;
    }
}
```

Call `Refresh(owner, context)` manually when your game tick polls input before `GameWorld::UpdateGameObjects` (e.g. character controller in `Simulate` after a custom input pass).

---

## AI

`SimulateGameAi` runs, in order: `ProcessNavMeshAgents` → `ProcessPerceptionSensors` → each enabled `AiAgentComponent::SubsystemTick`.

### `AiAgentComponent`

**Consumed by:** `SimulateGameAi` (not `OnUpdate` on the component)

```cpp
auto* agent = enemy->AddComponent<AiAgentComponent>();
AiBlackboard& bb = agent->GetBlackboard();
bb.SetFloat(0, playerX);   // grid goal X when using NavMeshAgent grid mode
bb.SetFloat(1, playerZ);
agent->SetMaxSpeed(4.5F);
agent->SetSteeringPlane(AiSteeringPlane::XzWorld);
agent->SetFsmEnabled(true);
```

### `GridNavAgent2DComponent` + `GridPathFollower2DComponent` + `GridNavTarget2DComponent`

**2D tilemap pathfinding** on the XY plane via sibling `TilemapGameplayGridComponent`. Run `ProcessGridNavAgents2D(world, deltaTime)` each frame (called automatically from `SimulateGameAi`).

```cpp
#include "afire/ecs/components/ai/GridNavAgent2DComponent.hpp"
#include "afire/ecs/components/ai/GridPathFollower2DComponent.hpp"
#include "afire/ecs/components/ai/GridNavTarget2DComponent.hpp"
#include "afire/ai/NavigationSubsystem.hpp"

// Tilemap board (already has TilemapGameplayGridComponent):
mapGo->AddComponent<TilemapGameplayGridComponent>()->SetAutoRebake(true);

// Click-to-move player:
auto* nav = player->AddComponent<GridNavAgent2DComponent>();
nav->SetGridSourceObject(mapGo);
nav->SetGoalMode(GridNavGoalMode2D::WorldPosition);
nav->SetGoalWorldPosition({goalX, goalY});
nav->SetSyncToAiAgent(false);  // use follower instead of AiAgent steering

auto* follower = player->AddComponent<GridPathFollower2DComponent>();
follower->SetMaxSpeed(7.0F);
follower->SetMode(GridPathFollower2DMode::Transform);

// Each frame (before UpdateGameObjects for follower motion):
ProcessGridNavAgents2D(world, timing.deltaTimeSeconds);
```

| Component | Role |
|-----------|------|
| `GridNavAgent2DComponent` | A* replan on `TilemapGridFrame`; stores cell path + world waypoints |
| `GridPathFollower2DComponent` | Moves transform or `Rigidbody2D` along waypoints (priority 125) |
| `GridNavTarget2DComponent` | Marker on goal entities; optional snap-to-walkable-cell |

**Goal modes** (`GridNavGoalMode2D`):

- `TargetObject` — follow `goalTarget` transform (pair with `GridNavTarget2DComponent`)
- `WorldPosition` — fixed world XY (mouse pick in tilemap demos)
- `GridCell` — explicit `{x, y}` cell index

When `SetSyncToAiAgent(true)` (default), the polyline is copied into `AiAgentComponent` — use with `SetSteeringPlane(AiSteeringPlane::XyRigidbody2D)` for steering-based enemies.

```cpp
// Enemy chases player on tilemap grid:
enemy->AddComponent<AiAgentComponent>()->SetSteeringPlane(AiSteeringPlane::XyRigidbody2D);
auto* chase = enemy->AddComponent<GridNavAgent2DComponent>();
chase->SetGridSourceObject(mapGo);
chase->SetGoalMode(GridNavGoalMode2D::TargetObject);
chase->SetGoalTarget(player);
player->AddComponent<GridNavTarget2DComponent>();
```

### `PatrolPathComponent` + `NavMeshAgentComponent`

**PatrolPath** stores local waypoints; **NavMeshAgent** copies them into `AiAgentComponent::pathWorldPolylineXZ` each AI tick (or runs legacy bitmap grid A* on the XZ plane when `UseGridPathfinding()` is true). For **2D tilemaps**, prefer `GridNavAgent2DComponent`.

```cpp
// Waypoint object (or same object as agent):
auto* path = pathObj->AddComponent<PatrolPathComponent>();
path->GetWaypoints().PushBack({0.0F, 0.0F, 0.0F});
path->GetWaypoints().PushBack({8.0F, 0.0F, 0.0F});
path->GetWaypoints().PushBack({8.0F, 0.0F, 8.0F});
path->SetLooping(true);

enemy->AddComponent<AiAgentComponent>();
auto* nav = enemy->AddComponent<NavMeshAgentComponent>();
nav->SetPatrolPathObject(pathObj);

// Optional grid replan to blackboard goal (slots 0,1 = world X/Z):
nav->SetUseGridPathfinding(true);
nav->SetGridOriginXZ({-32.0F, -32.0F});
nav->SetGridCellSize(1.0F);
```

### `PerceptionSensorComponent`

**Consumed by:** `ProcessPerceptionSensors` — fills `GetDetectedObjects()` each frame (sight cone + hearing radius).

```cpp
auto* sense = guard->AddComponent<PerceptionSensorComponent>();
sense->SetSightRadius(18.0F);
sense->SetSightFovDegrees(110.0F);
sense->SetHearingRadius(10.0F);

// After SimulateGameAi:
for (GameObject* target : sense->GetDetectedObjects()) {
    (void)target;
}
```

---

## Audio

`Game::OnUpdate` calls `ProcessSoundCues`, which runs `ProcessAudioListeners`, then `ProcessAmbientZones`, then flushes cues.

### `AudioListenerComponent`

```cpp
cameraGo->AddComponent<AudioListenerComponent>()->SetPriority(10);
```

Without an explicit listener, spatial audio falls back to the main 3D camera pose.

### `SoundCueComponent`

```cpp
auto* cue = player->AddComponent<SoundCueComponent>();
cue->Queue(jumpClip, 0.9F);

// Spatial one-shot at world position:
const Matrix4& wm = player->GetWorldMatrix();
const Vector3 pos{wm.m[12], wm.m[13], wm.m[14]};
cue->QueueAtWorld(landClip, 0.7F, pos, 1.0F, 1.0F, 48.0F);
```

Background music (C++): `context.TryGetSoundEngine()->SetBackgroundMusic(bgm, 0.3F, true)`.  
Background music (C#): `context.TrySetBackgroundMusic("assets/audio/….wav", 0.3f, loop: true)` (no managed `SoundEngine` handle).

### `AmbientZoneComponent`

**Consumed by:** `ProcessAmbientZones` — when the listener is inside, scales master one-shot volume (`volumeScale`). Higher `priority` wins.

```cpp
auto* zone = cave->AddComponent<AmbientZoneComponent>();
zone->SetShape(VolumeShape::Sphere);
zone->SetHalfExtents({10.0F, 10.0F, 10.0F});
zone->SetVolumeScale(0.7F);
zone->SetPriority(3);
```

---

## UI

### `UiCanvasComponent`

```cpp
#include "afire/ui/Ui.hpp"

auto canvas = uiRoot->AddComponent<UiCanvasComponent>();
canvas->SetSortOrder(0);
canvas->SetTheme(Ui::UiTheme::ClassicMint());

Ui::IUiControlsFactory& factory =
    Ui::UiSystem::Get().GetActiveBackendPtr()->GetControlsFactory();
Ui::PanelDesc panelDesc{};
panelDesc.id = Utf8String("hud");
auto panel = factory.CreatePanel(panelDesc);
canvas->SetRoot(MoveTemp(panel));

// Each frame:
ProcessUiCanvasesInput(world, input, fbW, fbH);
// After world.Rendering().FillLit (or equivalent):
PaintUiCanvases(world, params, fbW, fbH);
```

---

## World

### `SceneSpatialPolicyComponent`

```cpp
go->AddComponent<SceneSpatialPolicyComponent>(ScenePartitionKind::BoundingVolumeHierarchy);
```

Affects `Scene::ForEachDrawableInViewFrustum` partition strategy.

### `TimeOfDayDriverComponent`

**Consumed by:** `ProcessTimeOfDayDrivers` before scene lighting resolve

Drives `SceneRenderParams::useTimeOfDay` and `timeOfDay` (0 = midnight, 0.5 = noon). When `loop` is **true** and `dayLengthSeconds > 0`, `ProcessTimeOfDayDrivers` advances time each `world.Rendering().FillLit` call. Set `loop = false` when your gameplay code owns the clock (see `TimeOfDayDemo`).

```cpp
auto* tod = worldRoot->AddComponent<TimeOfDayDriverComponent>();
tod->SetTimeOfDay(0.35F);
tod->SetDayLengthSeconds(90.0F);
tod->SetLooping(true);
tod->SetPriority(1);
```

### `SpawnPoint2DComponent`

**Kind:** `SpawnPoint2D` · **Resolved by:** `FindSpawnPoint2D` / `SpawnPoint2DService`

2D counterpart to `SpawnPointComponent`: world XY from the transform, planar facing from local Z rotation (or explicit radians), optional `teamId`.

```cpp
#include "afire/ecs/components/world/SpawnPoint2DComponent.hpp"
#include "afire/scene/core/spawn/SceneSpawn2D.hpp"

auto* spawn = marker->AddComponent<SpawnPoint2DComponent>();
spawn->SetSpawnName("PlayerStart");
spawn->SetUseTransformFacing(true);

const SceneSpawnPose2D pose = FindSpawnPoint2D(world, "PlayerStart");
```

---

## Gameplay

Shared routing for teams, damage, interaction, and inventory lives in **`afire/gameplay/`** — see [Gameplay kit](09-gameplay-kit.md). Combat entry points: `Combat2DTarget` / `Combat3DTarget` (`afire/gameplay/Combat2D.hpp`, `Combat3D.hpp`).

### `HealthComponent` + `DamageableComponent`

```cpp
auto* hp = enemy->AddComponent<HealthComponent>(100.0F);
auto* dmg = enemy->AddComponent<DamageableComponent>();
dmg->SetDamageMultiplier(1.5F);  // vulnerable to fire, etc.

float applied = dmg->ApplyDamage(25.0F, player);
hp->SetOnDeath([](GameObject& self, GameObject* killer) {
    (void)killer;
    self.GetWorld().DestroyGameObject(&self);
});
```

Listen for combat feedback:

```cpp
void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override {
    if (id == SignalId::DamageApplied) {
        const auto* d = static_cast<const DamageSignalPayload*>(payload.ptr);
        // d->applied, d->instigator, d->target
    }
}
```

### `InteractableComponent`

**Kind:** `Interactable` · **Optional sibling:** `TriggerVolume2DComponent` or `TriggerVolume3DComponent` for range

Generic use/interact prompt. `TryInteract(instigator)` runs when the instigator is in range (2D/3D trigger overlap, else 3D radius around owner transform) and passes optional tag filter. Pair with **`Usable3DComponent`** for FPS **E** key polling on the same entity.

```cpp
#include "afire/ecs/components/gameplay/InteractableComponent.hpp"

auto* chest = chestGo->AddComponent<InteractableComponent>();
chest->SetPromptText("Open");
chest->SetInteractionRadius(1.5F);
chest->SetRequiredInstigatorTag("player");
chest->SetOnInteract([](GameObject& instigator) {
    (void)instigator;
    // open inventory UI
});

// Or use the shared processor (same logic as ProcessInteractables2D):
GameplayInteractionProcessor processor{};
processor.ProcessInteractPress(world, *player);
```

### `GameplayTeamComponent`

**Kind:** `GameplayTeam` · **Resolved by:** `GameplayTeamAffiliation::Resolve` (parent chain)

Assigns a `GameplayTeamId` used by `GameplayTeamPolicy` when applying damage through `Combat2DTarget` / `Combat3DTarget`.

```cpp
#include "afire/ecs/components/gameplay/GameplayTeamComponent.hpp"

player->AddComponent<GameplayTeamComponent>()->SetTeamId(1);
```

### `GameplayInventoryCollectorComponent`

**Kind:** `GameplayInventoryCollector` · **Implements:** `IGameplayInventorySink`

Default inventory hook on the collector object. Emits `SignalId::ItemCollected` and optional `SetOnItemReceived` callback. `PickupComponent` delivers here when no `SetOnCollected` callback is set.

```cpp
#include "afire/ecs/components/gameplay/GameplayInventoryCollectorComponent.hpp"

player->AddComponent<GameplayInventoryCollectorComponent>();
```

### `PickupComponent`

**Kind:** `Pickup` · **Sibling:** `TriggerVolume2DComponent` (recommended)

Collectible item. Auto-collects on `Physics2DTriggerEnter` when enabled, or via `InteractableComponent::TryInteract`. Defers owner destroy to end of physics step to avoid signal re-entrancy crashes.

```cpp
#include "afire/ecs/components/gameplay/PickupComponent.hpp"

gem->AddComponent<TriggerVolume2DComponent>(TriggerVolume2DShape::Circle);
gem->GetComponent<TriggerVolume2DComponent>()->SetRadius(0.4F);

auto* pickup = gem->AddComponent<PickupComponent>();
pickup->SetItemId("gem");
pickup->SetQuantity(1);
pickup->SetAutoCollectOnTriggerEnter(true);
pickup->SetDestroyOwnerOnCollect(true);
pickup->SetOnCollected([](GameObject& collector, const char* itemId, int qty) {
    (void)collector;
    (void)itemId;
    (void)qty;
});
// Without SetOnCollected, TryCollect uses GameplayPickupDelivery → GameplayInventoryCollectorComponent.

// `PhysicsSubsystem::Simulate2D` flushes the shared destroy queue; optional extra flush:
world.FlushPendingDestroyGameObjects();
```

**Pool + dissolve (P0 gems):** set `SetDestroyOwnerOnCollect(false)`, run dissolve/VFX in `SetOnCollected`, then `ResetForRespawn()` and `GameObjectPool::Release` when the effect finishes. Disable `SetAutoCollectOnTriggerEnter` during dissolve to avoid re-entry.

### `Scene2DCompositeViewComponent`

**Kind:** `Scene2DCompositeView` · **Submit:** `CollectScene2DCompositeViews` → GPU capture + HUD blit

Authoring hook for minimap / fog / outline. Pairs `RenderTexture` (capture) with `Texture2D` (HUD atlas layer).

```cpp
#include "afire/ecs/components/rendering/Scene2DCompositeViewComponent.hpp"

auto* view = flow->AddComponent<Scene2DCompositeViewComponent>();
view->SetFeature(Scene2DCompositeFeature::Minimap);
view->SetTarget(minimapRenderTexture);
view->SetHudTexture(minimapHudTexture);
view->SetWorldCapture(mapCenter, orthoHalfExtent);
view->SetScreenRect(0.82F, 0.02F, 0.16F, 0.16F);
```

Minimap RTs should use `RenderTextureFormat::Rgba8Unorm` when blitting to the UI atlas. See [2D runtime limits](../8-2d-game/08-scene2d-runtime-limits.md).

### `GameStateComponent`

**Kind:** `GameState` · **Design:** State pattern with optional push/pop stack for pause menus.

```cpp
#include "afire/ecs/components/gameplay/GameStateComponent.hpp"

auto* flow = manager->AddComponent<GameStateComponent>(GameFlowState::Playing);
flow->SetOnTransition([](GameFlowState prev, GameFlowState next, GameObject& owner) {
    (void)prev;
    (void)owner;
    if (next == GameFlowState::Victory) {
        // celebration VFX, disable player input, etc.
    }
});

if (pausePressed) {
    flow->PushState(GameFlowState::Paused);
}
if (resumePressed) {
    flow->PopState();
}

flow->RequestState(GameFlowState::Victory);  // emits GameStateChanged to siblings
```

| `GameFlowState` | Typical use |
|-----------------|-------------|
| `Intro` | Title / cutscene |
| `Playing` | Normal gameplay |
| `Paused` | Menu overlay |
| `Victory` / `Defeat` | End states |

### `GameFlowTriggerComponent`

**Kind:** `GameFlowTrigger` · **Design:** Mediator — bridges world signals to `GameStateComponent::RequestState`.

Attach to the object that **receives** the source signal (trigger volume owner for `TriggerEnter`, player for `Died`). Point `SetStateOwner` at the object that owns `GameStateComponent` when they differ.

```cpp
#include "afire/ecs/components/gameplay/GameFlowTriggerComponent.hpp"

// Goal zone on goalTriggerGo:
goalTriggerGo->AddComponent<TriggerVolume2DComponent>(TriggerVolume2DShape::Box, {2.0F, 3.0F});
auto* goalFlow = goalTriggerGo->AddComponent<GameFlowTriggerComponent>();
goalFlow->SetSource(GameFlowTriggerSource::TriggerEnter);
goalFlow->SetTargetState(GameFlowState::Victory);
goalFlow->SetInstigatorNameFilter("Player");
goalFlow->SetStateOwner(gameFlowGo);  // gameFlowGo owns GameStateComponent

// Player death → defeat:
player->AddComponent<GameFlowTriggerComponent>();
auto* deathFlow = player->GetComponent<GameFlowTriggerComponent>();
deathFlow->SetSource(GameFlowTriggerSource::Died);
deathFlow->SetTargetState(GameFlowState::Defeat);
deathFlow->SetStateOwner(gameFlowGo);
```

`OnGameState` source listens for `GameStateChanged` on the **same** `GameObject` — use for chained reactions (e.g. enable HUD only when `Playing`).

---

## Typical object recipes

### 2D platformer player

```cpp
player->AddComponent<TransformComponent>();
player->AddComponent<SpriteComponent>(heroTex);
player->AddComponent<Sprite2DCharacterAnimFsmComponent>();
player->AddComponent<SpriteAnimatorComponent>();
player->AddComponent<BoxCollider2DComponent>();
player->AddComponent<Rigidbody2DComponent>(RigidbodyBodyType2D::Dynamic, 1.0F);
player->AddComponent<CharacterController2DComponent>();
player->AddComponent<AnimationHitbox2DComponent>();  // melee window
auto* map = player->AddComponent<InputActionMapComponent>();
map->BindAxis1D("MoveX", GLFW_KEY_A, GLFW_KEY_D, GLFW_KEY_LEFT, GLFW_KEY_RIGHT);
map->BindButton("Jump", GLFW_KEY_SPACE);
map->BindButton("Attack", GLFW_KEY_J);
auto* input = player->AddComponent<PlayerInputComponent>();
input->SetActionMap(map);
player->AddComponent<SoundCueComponent>();
player->AddComponent<HealthComponent>(100.0F);
player->AddComponent<DamageableComponent>();
```

### 2D camera rig with parallax + shake

```cpp
cameraGo->AddComponent<Camera2DComponent>()->SetHalfExtentY(6.5F);
cameraGo->AddComponent<Camera2DRigComponent>()->SetTarget(player);
cameraGo->AddComponent<ScreenShakeComponent>();

bgLayer->AddComponent<SpriteComponent>(mountainsTex, ...);
auto* parallax = bgLayer->AddComponent<ParallaxLayerComponent>();
parallax->SetFactorX(0.18F);
parallax->SetCameraReference(cameraGo);
```

### Gem pickup

```cpp
gem->AddComponent<SpriteComponent>(gemTex, ...);
gem->AddComponent<TriggerVolume2DComponent>(TriggerVolume2DShape::Circle);
gem->GetComponent<TriggerVolume2DComponent>()->SetRadius(0.4F);
gem->AddComponent<PickupComponent>()->SetItemId("gem");
```

### 3D skinned enemy

```cpp
enemy->AddComponent<TransformComponent>();
enemy->AddComponent<SkinnedMeshComponent>(mesh);
enemy->AddComponent<MaterialComponent>(tex);
enemy->AddComponent<Character3DAnimFsmComponent>();
enemy->AddComponent<AnimatorComponent>(skeleton, 0);
enemy->AddComponent<CapsuleCollider3DComponent>(0.4F, 1.8F);
enemy->AddComponent<Rigidbody3DComponent>();
enemy->AddComponent<HealthComponent>(50.0F);
enemy->AddComponent<DamageableComponent>();
```

### 3D patrolling guard

```cpp
enemy->AddComponent<TransformComponent>();
enemy->AddComponent<SkinnedMeshComponent>(mesh);
enemy->AddComponent<AiAgentComponent>();
enemy->AddComponent<NavMeshAgentComponent>()->SetPatrolPathObject(patrolPathObj);
enemy->AddComponent<PerceptionSensorComponent>();
enemy->AddComponent<HealthComponent>(80.0F);
```

### Static 2D level chunk

```cpp
level->AddComponent<TransformComponent>();
level->AddComponent<TilemapComponent>(...);
level->AddComponent<TilemapCollider2DComponent>();
```

---

## FPS campaign components (3D)

Authored `.afirescene` kinds for AfireDemo **#32 / U** (`FpsCampaignSession`). Field-level tables and snapshot payloads: [FPS campaign components](../9-3d-game/11-fps-campaign-components.md) · roadmap: [`FPS_CAMPAIGN_ROADMAP.md`](../../FPS_CAMPAIGN_ROADMAP.md).

| Kind | Component | Role |
|------|-----------|------|
| `HitscanWeapon3D` | `HitscanWeapon3DComponent` | Raycast weapon on player or pickup template |
| `WeaponLoadout3D` | `WeaponLoadout3DComponent` | Slot list + equip for **Q** |
| `WeaponPickup3D` | `WeaponPickup3DComponent` | Trigger pickup (`pickupOnce` default) |
| `AmmoGrant3D` | `AmmoGrant3DComponent` | Trigger ammo (`grantOnce` default) |
| `Usable3D` | `Usable3DComponent` | **E** + `InteractableComponent` |
| `Projectile3D` | `Projectile3DComponent` | Kinematic projectile; bind queries at map finalize |
| `CheckpointVolume3D` / `LastCheckpoint3D` | checkpoint components | F5 save hints |
| `DamageZone3D` / `ShootingTarget3D` | training / hazards | DPS zones, regen targets |
| `LevelPortal` | `LevelPortalComponent` | Map transitions |
| `LevelPresentation` | `LevelPresentationComponent` | Lighting profile per map |
| `EncounterMarker` | `EncounterMarkerComponent` | Encounter id for director |
| `EnemySpawnPoint3D` | `EnemySpawnPoint3DComponent` | Prefab spawn waves |
| `ObjectiveMarker` | `ObjectiveMarkerComponent` | Mission metadata |

---

## Serialization

Scene format **`afire_scene_v4`** captures a subset of components via `ComponentSnapshotRegistry`. Registered kinds include Transform, Mesh, Material, **`GltfSceneSource`** (`gltf_scene` — v1 path or **v2** with per-node mesh/material overrides), lights, cameras, 3D/2D physics, tilemap, gameplay, UI canvas, and more — see `SceneSerializer.cpp` `kCaptureOrder`.

**glTF prefabs:** A placed prefab with `gltf_scene` expands at load into child nodes tagged with `GltfInstanceNodeComponent`. The editor saves only the root entity plus override records (not the full expanded subtree) to avoid duplicate meshes on reload. See [`AFIRE_EDITOR_PLAN.md`](../../../AFIRE_EDITOR_PLAN.md) §4.1.

Components without handlers still work at runtime; they are omitted from saved scenes until a handler is added.

---

## Related chapters

- [ECS and Scene](06-ecs-and-scene.md) — `GameObject`, signals, submit hand-off
- [Colliders](../5-physics/03-colliders.md) — layer masks, triggers
- [Sound Cues](../6-sound/03-cues.md) — mixer and spatial audio
- [Cameras in 3D](../3-3d-graphics/02-cameras-3d.md) — fly camera vs ECS rigs
- [FPS campaign components](../9-3d-game/11-fps-campaign-components.md) — multi-map demo **#32**
- [`ARCHITECTURE_AND_DEVELOPER_GUIDE.md`](../../ARCHITECTURE_AND_DEVELOPER_GUIDE.md) — contributor deep-dive
