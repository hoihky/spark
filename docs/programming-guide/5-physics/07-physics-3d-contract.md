# Physics 3D Contract

This chapter summarizes **what Spark 3D physics guarantees** for gameplay programmers — aligned with `PhysicsShowcase3DDemo` and `PhysicsSubsystem` sources. Covers OPEN_WORLD **A4 / A4b** (fixed step + determinism hooks).

## Simulation entry points

| Call | Includes |
|------|----------|
| `Simulate3D(timing)` | Rigidbodies (accumulator may emit 0..N fixed steps from render `deltaTime`) |
| `SimulateAll3D(timing)` | Above + character controllers + trigger volume sync + query cell sync |
| `Step3D(fixedDt)` / `PhysicsWorld3D::Step(fixedDt)` | **Exactly one** rigidbody step with the given dt — no frame accumulator |
| `StepAll3D(fixedDt)` | One fixed tick: rigidbodies → characters → triggers |

### C++

```cpp
// Variable or accumulator-driven (set fixedSimulationTimestep / EnableFixedStep):
physics.SimulateAll3D(world, timing);

// Game-owned fixed clock (decoupled from render deltaTime):
constexpr float kFixedDt = 1.0F / 60.0F;
world.Physics(physics).StepAll3D(kFixedDt);
```

## Fixed step vs variable delta (A4b)

| Mode | How to enable | Behavior |
|------|---------------|----------|
| **Variable** (default) | `fixedSimulationTimestep == 0` / `DisableFixedStep()` | `Simulate` runs one step = frame `deltaTime` |
| **Fixed via Simulate** | `EnableFixedStep(1/60)` or set `fixedSimulationTimestep` | Accumulator on `PhysicsFixedStepClock`; each step uses fixed dt |
| **Fixed via Step** | Call `Step` / `StepAll3D` yourself | Full control; render interpolation is the game’s job |

`Step` does **not** advance the `Simulate` accumulator. Prefer one ownership model per game (either accumulator `Simulate` **or** explicit `Step` ticks).

## Determinism hooks (A4)

Spark documents a **repro-oriented** contract — not bit-identical cross-platform float determinism:

1. **Fixed dt** — same `fixedDt` every tick (above).
2. **Stable ordering** — with `PhysicsWorld3DSettings::stableSimulationOrdering` (default **true**), dynamic bodies and baked colliders are sorted by ascending `EntityId` before integrate / contact solve.
3. **Seedable RNG** — `world.GetSimulationRng()` / `world.Simulation().Rng()` (`SimulationRng`). Seed once per session; `Fork(streamId)` for independent encounter streams.
4. **Replay buffer** — optional `PhysicsSimulationDomain3D` recording (existing) for scrubbing rigidbody state.

**Not guaranteed:** identical floats across CPU architectures, compiler flags, or after non-deterministic content load order that assigns different `EntityId`s. For QA, freeze content spawn order and seed the RNG.

### Recommended frame sketch

```cpp
physics.GetWorld3D().EnableFixedStep(1.0F / 60.0F);
world.GetSimulationRng().Seed(sessionSeed);

// OnUpdate:
world.Physics(physics).SimulateAll3D(timing);  // or StepAll3D in a while(accumulator) loop
```

### C\#

```csharp
_physics.SimulateAll3D(World, timing);
```

### Python

```python
context.physics.simulate_all_3d(world, timing)
```

## Query contract

- Queries share **broad-phase cell size** with `PhysicsWorld3D` after each simulate.
- Call `GetQueries3D().RebuildStatics(world)` after bulk static spawn.
- Dynamic rebuild: `RebuildDynamics` when adding many moving props mid-level.

### C++

```cpp
physics.GetQueries3D().RebuildStatics(world);
```

### C\#

```csharp
_physics.GetQueries3D().RebuildStatics(World);
```

### Python

```python
pass
```

## Trigger contract

- `TriggerVolume3DComponent` dispatches `SignalId::Physics3DTriggerEnter` / `Exit` to **siblings** on the same object.
- Collider must overlap; rigidbody optional depending on setup.

### C++

```cpp
void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override {
    if (id == SignalId::Physics3DTriggerEnter) {
        GameObject* other = static_cast<GameObject*>(payload.ptr);
    }
}
```

### C\#

```csharp
// GameComponent subclass OnSignal override in managed component when used.
```

### Python

```python
def on_signal(self, owner, signal_id, payload):
    pass
```

## Character controller contract

- Motor resolves against static + dynamic colliders baked that frame.
- Not a full rigidbody — use `Rigidbody3D` for throwing props.

## CCD / fast movers (OPEN_WORLD E5)

| Setting / flag | Role |
|----------------|------|
| `sweptStaticCcdBinaryIterations` | Binary search vs baked statics (0 = off) |
| `sweptDynamicCcdBinaryIterations` | Relative-motion search vs other dynamics (0 = off) |
| `ccdAgainstCharacterControllers` | Include `CharacterController3D` as kinematic CCD obstacles |
| `Rigidbody3DComponent::continuousCollision` | Per-body opt-out (default **true**) |

Each substep freezes planned translations, then clamps movers against that catalog so closing partners are not treated as stationary. Raise static/dynamic iterations and/or `substeps` for thin thrown props — showcase **carry/throw** scene.

## Layering / filtering

Use gameplay tags + ignore lists in query filters where exposed in query API; default queries hit all registered colliders unless demo adds filters.

Further depth: [Collision layers](08-collision-layers-and-filters.md) · [Triggers & showcase](09-triggers-contacts-and-showcase.md) (Part 5 closing chapter).
