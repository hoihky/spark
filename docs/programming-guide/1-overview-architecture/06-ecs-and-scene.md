# ECS and Scene

Spark ECS is **gameplay-oriented**: entities are `GameObject`, data and behavior are `GameComponent` derivatives looked up by `ComponentKind`. There is no archetype/query DSL — use **`world.Entities()`** (`WorldEntities`) for iteration and **`world.QueryObjects()`** (`WorldQuery`) for batched gathers.

`Scene` is a **read/query façade** over the same `GameWorld` the game mutates; rendering uses `world.Rendering().FillLit(world, …)` rather than Scene iterators in most games.

## Entity: `GameObject`

| Field / API | Purpose |
|-------------|---------|
| `GetId()` / `GetEntityId()` | Stable monotonic `EntityId` (not reused after destroy) |
| `GetHandle()` | Weak `EntityHandle` (`id` + generation) — prefer over raw pointers across frames |
| `SetEnabled` / `IsEnabledInHierarchy` | Disable update + active iteration / submit for this subtree (`SetActive` is an alias) |
| `SetLayer` / `GetLayer` | Gameplay layer `0–31` for `LayerMask` queries |
| `MarkPersistent` | Clears scene instance id (survives level submit filters as manager/player) |
| `GetName()` | Debug `Utf8String` |
| `GetParent()` / `SetParent()` | Hierarchy |
| `GetWorldMatrix()` | Composed TRS from root |
| `AddComponent<T>()` | Factory + `OnAttach` |
| `GetComponent<T>()` | Lookup by `T::TypeKind` |
| `EmitSignal()` | Same-object component messaging |
| `SetTag` / queries | Lightweight grouping |

```cpp
EntityHandle handle = enemy->GetHandle();
// later / next frame:
if (GameObject* live = world.Entities().TryResolve(handle)) {
    live->SetEnabled(false);  // skips OnUpdate and ForEachActive / lit submit
}
```

```cpp
template<typename T, typename... Args>
T* AddComponent(Args&&... args);
```

## Component base: `GameComponent`

```cpp
virtual void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context);
virtual void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload);
virtual int UpdatePriority() const noexcept { return 0; }
```

Each `GameObject` **stable-sorts** components by `UpdatePriority()` before `OnUpdate`. Disabled objects (`SetEnabled(false)`) skip the whole update.

| Priority | Examples |
|----------|----------|
| 50 | `PlayerInputComponent`, `BillboardComponent` |
| 100 | Character / sprite FSM drivers |
| 200 | `AnimatorComponent`, `SpriteAnimatorComponent` |
| 215 | Sprite animation events, `AnimationHitbox2D` |
| 290–300 | Parallax, screen shake, camera rigs |

Full table: [Game Component Reference](07-game-component-reference.md#update-priorities).

## `GameWorld` and facets

Prefer **facets** over flat `GameWorld` helpers for entity and asset work (same pattern in C#: `world.Entities`, `world.Assets`).

| Facet | C++ | Typical use |
|-------|-----|----------------|
| Entities | `world.Entities()` | `Create`, `Destroy`, `SetParent`, `ForEachActive`, `ForEachComponent` |
| Query | `world.QueryObjects()` | `CollectWithTag`, `CollectWithComponent`, filtered `Collect` |
| Assets | `world.Assets()` | Load/register textures, glTF, pump async jobs |

**Canonical C++ sample:** `Platformer2DDemo` and `src/spark/demo/platformer2d/*` use `world.Entities().Create()`, `world.Assets().RegisterTexture`, and `world.Entities().ForEach` for level teardown.

Low-level `GameWorld` lifecycle methods remain (`CreateGameObject`, `DestroyGameObject`, …) and are what `WorldEntities::Create()` delegates to.

**Assets:** `world.Assets()` — `RegisterMesh`, `RegisterTexture`, `LoadGltf`, async `RequestGltf` + `Pump`. **UI fonts** stay on `GameWorld`: `SetUiFont` / `SetUiBoldFont`.

```cpp
void UpdateGameObjects(const FrameTiming& timing, IEngineContext& context);
```

## Concept: create a player entity

### C++

```cpp
GameObject* player = world.Entities().Create();
player->SetTag("player");
TransformComponent* tr = player->AddComponent<TransformComponent>();
tr->SetTranslation({0.0F, 1.0F, 0.0F});
player->AddComponent<Rigidbody2DComponent>();
player->AddComponent<SpriteComponent>(tex, tint, uv, sortOrder);
```

### C\#

```csharp
var player = world.CreateGameObject("Player");
player.SetTag("player");
player.GetOrAddTransform().SetTranslation(new Vector3(0, 1, 0));
player.AddRigidbody2D();
player.AddSprite("game/hero", tint, uv, sortOrder: 100);
```

### Python

```python
player = world.create_game_object("Player")
player.set_tag("player")
player.get_or_add_transform().set_translation(Vector3(0, 1, 0))
player.add_rigidbody_2d()
player.add_sprite("game/hero", tint, uv, sort_order=100)
```

## Concept: hierarchy

Parent transforms compose automatically:

### C++

```cpp
GameObject* root = world.Entities().Create();
GameObject* child = world.Entities().Create();
world.Entities().SetParent(child, root);
root->AddComponent<TransformComponent>()->SetTranslation({10, 0, 0});
child->AddComponent<TransformComponent>()->SetTranslation({0, 2, 0});
// child world ≈ (10, 2, 0)
```

### C\#

```csharp
world.SetParent(child, root);
root.GetOrAddTransform().SetTranslation(new Vector3(10, 0, 0));
child.GetOrAddTransform().SetTranslation(new Vector3(0, 2, 0));
```

### Python

```python
world.set_parent(child, root)
root.get_or_add_transform().set_translation(Vector3(10, 0, 0))
child.get_or_add_transform().set_translation(Vector3(0, 2, 0))
```

## Concept: queries, tags, and layers

### C++

```cpp
GameObject* player = world.Entities().FindByTag("player");
enemy->SetLayer(2);
world.QueryObjects().CollectWithLayer(2, enemies);

world.Entities().View<MeshComponent, MaterialComponent>().Each(
    [](GameObject* go, MeshComponent& mesh, MaterialComponent& mat) { /* lit mesh */ });

GameObject* camGo = world.Entities().FindFirstWithComponents<Camera2DComponent>();
scene.FindWithTag("player");
scene.FindWithLayer(2);
```

**Multi-scene:** `scenes.FindSceneByName("Hub")`, `SceneEntityRef::FromObject(*go)` for cross-scene weak refs, `go->MarkPersistent()` for manager/player objects.

**Prefabs:** pass `PrefabOverrideMap` via `PrefabInstantiateOptions::overrides` to set tag/layer/enable/pose by object name after load.

### C\#

```csharp
var player = world.FindGameObjectWithTag("player");
world.ForEachWithComponents<MeshComponent, MaterialComponent>(go => { });
```

### Python

```python
player = world.find_game_object_with_tag("player")
```

## Concept: signals (sibling-only)

`EmitSignal` dispatches to **components on the same `GameObject`**, not children. Example: goal trigger receives `Physics2DTriggerEnter` on the trigger object — put `GameFlowTriggerComponent` there, not on the player.

### C++

```cpp
void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override {
    if (id == SignalId::Physics2DTriggerEnter) {
        GameObject* other = static_cast<GameObject*>(payload.ptr);
    }
    if (id == SignalId::InputActionTriggered) {
        const char* action = static_cast<const char*>(payload.ptr);
        const auto phase = static_cast<InputActionPhase>(payload.a);
    }
    if (id == SignalId::DamageApplied) {
        const auto* dmg = static_cast<const DamageSignalPayload*>(payload.ptr);
    }
}
```

### C\#

```csharp
public override void OnSignal(GameObject owner, SignalId id, in SignalPayload payload)
{
    if (id == SignalId.Physics2DTriggerEnter) { /* ... */ }
}
```

### Python

```python
def on_signal(self, owner, signal_id, payload):
    if signal_id == SignalId.PHYSICS_2D_TRIGGER_ENTER:
        other = payload.ptr
```

Payload tables: [Game Component Reference — Signals](07-game-component-reference.md#signals-sparkecssignalhpp).

## `Scene` query layer

```cpp
void ForEachDrawable(const DrawableFn& fn);
void ForEachDrawableLod(Vector3 cameraPos, const LodDrawableFn& fn);
void ForEachDrawableLodInViewFrustum(Matrix4 viewProj, Vector3 cameraPos, const LodDrawableFn& fn);
void ForEachSkinnedDrawable(const SkinnedFn& fn);
void ForEachSkinnedDrawableLod(Vector3 cameraPos, const LodSkinnedFn& fn);
void ForEachSprite(const SpriteFn& fn);
void SetSpatialPartitionKind(ScenePartitionKind kind);
```

LOD callbacks receive a `MeshLodResolvedDraw` (selected mesh, distance, `paletteUpdateStride`) when `MeshLodComponent` is present.

Use for editor tooling, culling experiments, or custom render paths — production games usually call `world.Rendering().FillLit` directly on `GameWorld`.

## Concept: full render hand-off

### C++

```cpp
SceneRenderParams params{};
world.Rendering().FillLit(world, context, viewProj, camPos,
    lightDir, lightColor, lightIntensity, ambient, enableParticles,
    camRight, camUp, sceneTime, params);
PaintUiCanvases(world, params, fbW, fbH);
context.SetSceneRenderParams(params);
```

### C\#

```csharp
var p = new SceneRenderParams();
world.Rendering().FillLit(World, ctx, vp, camPos, ... , p);
PaintUiCanvases(World, p, fbW, fbH);
ctx.SetSceneRenderParams(p);
```

### Python

```python
# Host assembles params after on_update; call paint helpers when bound.
```

Part 1 foundations → [Game Component Reference](07-game-component-reference.md) · **Part 2**: [Sprites](../2-2d-graphics/01-sprites.md).
