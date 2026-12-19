# Scripting and bindings

Afire gameplay is **native C++ ECS first**. Optional hosts run **C\#** (`afire-sharp` + CoreCLR) and **Python** (`afire-python`) against the same components via generated interop.

Deep docs (outside this part):

| Document | Topic |
|----------|--------|
| [AFIRE_SHARP.md](../../AFIRE_SHARP.md) | Repo layout, CMake presets |
| [CSHARP_SCRIPTING.md](../../CSHARP_SCRIPTING.md) | `AfireScriptHost`, `HelloCsGame` |
| [COMPONENT_SCRIPT_CODEGEN.md](../../COMPONENT_SCRIPT_CODEGEN.md) | `component-script-catalog.json` → C ABI |
| [BINDINGS_COVERAGE.md](../../BINDINGS_COVERAGE.md) | What is / is not mirrored to C\# |

This chapter summarizes **how to work safely** in each language without duplicating those references.

## Single source of truth

```mermaid
flowchart LR
    HDR[C++ components] --> CAT[component-script-catalog.json]
    CAT --> ABI[AfireInterop C API]
    CAT --> CS[Afire.Bindings *.g.cs]
    CAT --> PY[afire-python wrappers]
```

1. Add or change a scriptable method in the catalog.  
2. Regenerate (`afire-sharp/tools/generate-csharp-bindings.sh`, python stubs as documented in repos).  
3. Update [component reference](07-game-component-reference.md) and relevant [Part 7](../7-game-components-usage/00-introduction.md) chapter.

## `GameWorld` facets (C++ and C\#)

C++ groups world services behind **views** returned from `GameWorld` (`include/afire/scene/core/world/*.hpp`). C# mirrors the same names on `Afire.Bindings.GameWorld` (see [API polish](../../API_POLISH.md)).

| C++ | C# | Asset / gameplay notes |
|-----|-----|------------------------|
| `world.Entities()` | `world.Entities` | Create, destroy, reparent, queries |
| `world.Assets()` | `world.Assets` | **Load/register/pump glTF & textures** (replaces flat `GameWorld` asset methods) |
| `world.Physics(physics)` | `world.Physics` | 2D/3D step, layers |
| `world.Simulation()` | `world.Simulation` | Components, VFX, audio, AI, **`RunGameplaySlice`**, **`ProcessGridNav2D`** |
| `world.Gameplay()` | `world.Gameplay` | **`InteractPress`** / `AfterPhysics2D` |
| `world.Rendering()` | `world.Rendering` | Standard-lit submit |
| `world.QueryObjects()` | `world.Query` | Tag/component collect |

Canonical **2D C# loop** (mirrors `Platformer2DDemo`): `Physics.Simulate2D` → `Simulation.RunGameplaySlice` → game rules / `Gameplay.InteractPress` → shell `OnUpdate` → `Simulation.RunDefaultSlice` → lit/2D submit. Use `Simulation.ProcessGridNav2D(dt)` when you need nav without a full `RunAi` frame.

`Afire.Scripting.AfireGame` exposes `protected WorldAssets Assets` (obsolete alias `AssetCache`) and `protected WorldGameplay Gameplay`. Prefer **`world.Assets.LoadGltf`**, **`world.Assets.Pump`**, **`world.Assets.RegisterTextureFromFile`** over deprecated `GameWorld.LoadGltf`.

## Concept: C\# game entry

### C++

```cpp
// Native bootstrap only — your game may be entirely managed:
// AfireScriptHost loads assembly and calls managed Game::OnAttach.
```

### C\#

Games are **class libraries** loaded by native **AfireScriptHost** (CoreCLR). There is no `AfireScriptHost.Run<T>()` — register a factory and export `GameEntry.Initialize`:

```csharp
public sealed class MyGame : AfireGame  // or Game
{
    public override void OnAttach(IEngineContext context)
    {
        var go = World!.CreateGameObject("Player");
        go.GetOrAddTransform();
        go.AddRigidbody2D(RigidbodyBodyType2D.Dynamic, 1f);
    }
}

// GameEntry.cs
[ModuleInitializer]
internal static void Register() => GameBootstrap.Factory = static () => new MyGame();

[UnmanagedCallersOnly]
public static int Initialize(IntPtr hostApiPtr) => ScriptHostEntry.InitializeCore(hostApiPtr);
```

Launch with `afire-sharp/tools/run-afire-script-host.sh` (cwd = `AFIRE_ENGINE_ROOT`). Full demo catalog: sibling **afire-template** `C#/`. Details: [CSHARP_SCRIPTING.md](../../CSHARP_SCRIPTING.md).

### Python

```python
from afire import Game

class MyGame(Game):
    def on_attach(self, context):
        self.world.create_game_object("Player").get_or_add_transform()
```

## Concept: attach components from scripts

| Task | C\# | Python |
|------|----|--------|
| Known helper | `go.AddSprite(...)` | `go.add_sprite(...)` |
| Any `ComponentKind` | `GetOrAddComponent<T>()` | `get_or_add_default_component(ComponentKind.X)` |
| Field not bound | Signal / native callback | Same — extend catalog or C++ gameplay module |

### C\#

```csharp
player.AddCharacterController2D().SetMaxRunSpeed(7.5f);
```

### Python

```python
from afire._generated.component_kind import ComponentKind
player.get_or_add_default_component(ComponentKind.CharacterController2D)
```

## Intentionally C++-only (today)

Patterns skipped by bindgen (see [BINDINGS_COVERAGE.md](../../BINDINGS_COVERAGE.md)):

| Pattern | Workaround |
|---------|------------|
| `std::function` callbacks on components | `SignalId` on managed `Game` |
| Methods taking `GameObject& owner` for world queries | Use owner handle from your script |
| `SharedPtr` constructors for assets | `world.Assets.RegisterMesh` / `AddMesh` mirrors in `CppMirrors.g.cs` |
| AfireForge / editor / ImGui / save ABI | Deferred from C# Platformer milestone — see afire-sharp `C_SHARP_API.md` |
| Async glTF ready callbacks | `world.Assets.Pump` + `Is*Ready` |

**Reference sample:** afire-sharp `scripting/samples/PlatformerCsGame` (Platformer-scope loop on `AfireScriptHost`).

## Signals vs polling

Prefer **`PlayerInputComponent`** and semantic actions over raw GLFW in gameplay code — works the same in C++ `Simulate` and in C\# `OnUpdate` when components are mirrored.

### C++

```cpp
if (playerInput->WasActionPressedThisFrame("Jump"))
    controller->RequestJump();
```

### C\#

```csharp
if (input.WasActionPressedThisFrame("Jump"))
    controller.RequestJump();
```

### Python

```python
# Bindings for PlayerInput vary — check afire-python for generated methods.
```

## Python honesty

`afire-python` exposes a **subset** of `add_*` helpers. For uncovered kinds, use `ComponentKind` + default component stubs, or host C++ demos for full P0/scene flows until bindings land.

## Where examples live in this guide

- **Part 7** — per-family C++ / C\# / Python attach recipes  
- **Parts 8–9** — walkthroughs with script fallbacks called out  
- **Part 1 ch.07** — full field tables (language-agnostic names)

Next: [Debugging & diagnostics](14-debugging-and-diagnostics.md) · [Arcade single-file games](15-arcade-single-file-games.md) · [Part 2 — 2D graphics](../2-2d-graphics/01-sprites.md).
