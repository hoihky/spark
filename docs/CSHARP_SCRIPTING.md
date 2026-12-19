# C# interop (ClangSharp + AfireInterop)

> **Repository split:** Build interop, bindings, and `AfireScriptHost` from the **[afire-sharp](AFIRE_SHARP.md)** sibling repo. This document describes the architecture; paths below refer to **afire-sharp** unless noted.

Afire exposes a stable **C ABI** (`AfireInterop`) for managed games, editors, and tools. C# P/Invoke and component mirrors are **generated** from `native/include/afire/scripting/AfireInterop.h` (and generated component bindings) via **ClangSharp** and **ComponentMirrorCodegen**. Component headers are read from the **afire** engine tree (`AFIRE_ENGINE_ROOT`).

## Repository layout (afire-sharp)

| Path | Role |
|------|------|
| `scripting/bindings/generated/Afire.Bindings/` | Generated + companion C# (`Native.g.cs`, `Components/FromInterop/*.g.cs`, `CppMirrors.g.cs`, …) |
| `scripting/bindings/generator/` | `Afire.Bindings.Generator` (ClangSharp + mirror codegen) |
| `scripting/Afire.Scripting/` | Thin SDK: `ScriptHostEntry`, `GameBootstrap`, `AfireGame` helpers |
| `scripting/samples/HelloCsGame/` | Minimal sample DLL wired to `AfireScriptHost` |
| `scripting/samples/PlatformerCsGame/` | Platformer-scope reference (physics → gameplay slice → interact → lit) |
| `native/` | `AfireInterop`, optional `AfireScriptHost`, CoreCLR bridge sources |
| `cmake/DotNetHost.cmake` | Locates SDK **nethost** when building the host |

Native implementation: `native/src/afire/scripting/AfireInterop*.cpp`, `AfireScriptHost.cpp`, `CoreClrHost.cpp`, `ManagedGameBridge.cpp` (paths may vary slightly by branch; see afire-sharp `CMakeLists.txt`).

## Architecture

```mermaid
flowchart LR
  subgraph native [Native C++]
    Host[AfireScriptHost]
    Engine[Engine + Vulkan]
    Interop[AfireInterop C ABI]
    Host --> Engine
    Host --> Interop
    Engine --> Interop
  end
  subgraph managed [.NET 8]
    Entry[GameEntry / ScriptHostEntry]
    Game[YourGame : Game]
    Bindings[Afire.Bindings]
    Entry --> Game
    Game --> Bindings
  end
  Host -->|hostfxr| Entry
  Bindings -->|DllImport| Interop
```

| Piece | Role |
|-------|------|
| **AfireScriptHost** | Executable: **nethost** → **hostfxr** → game `.dll` → `Engine::Run()` with `ManagedGameBridge` |
| **AfireInterop** | Shared library: stable `afire_*` exports backed by C++ engine types |
| **Afire.Bindings.Generator** | ClangSharp → `Native.g.cs`; **ComponentMirrorCodegen** → `Components/FromInterop/*.g.cs` |
| **Afire.Scripting** | `ScriptHostEntry.Initialize`, `GameBootstrap`, optional `AfireGame` base |
| **HelloCsGame** | Minimal sample (`HelloGame` + `GameEntry`) — compile-check and host smoke test |
| **PlatformerCsGame** | Platformer-scope C# reference — `RunGameplaySlice` / `Gameplay.InteractPress` / lit submit |

## One-to-one C++ ↔ C# mapping

| C++ | C# |
|-----|-----|
| `Afire::FrameTiming` | `Afire.Bindings.FrameTiming` |
| `Afire::IGame` / `Afire::Game` | `Afire.Bindings.IGame` / `Game` |
| `Afire::IEngineContext` / `IInput` | `Afire.Bindings.IEngineContext` / `IInput` |
| `Afire::Scene` / `GameWorld` / `GameObject` | Same names under `Afire.Bindings` |
| `Afire::WorldAssets` / `world.Assets()` | `Afire.Bindings.WorldAssets` / `GameWorld.Assets` (asset load, pump, register) |
| `ComponentKind` | `AfireComponentKind` — must match `GameComponent.hpp` via `AfireInteropComponentKinds.h` |

Virtual gameplay APIs are mirrored as C# types that call `afire_*`. Structs/enums in `AfireInteropTypes.h` are emitted by ClangSharp with sequential layout.

**Pipeline details:** **[COMPONENT_SCRIPT_CODEGEN.md](COMPONENT_SCRIPT_CODEGEN.md)** (component script catalog, manifest, registry, coverage).

### Regenerate bindings

```bash
cd /path/to/afire-sharp
dotnet tool restore   # once, uses .config/dotnet-tools.json
export AFIRE_ENGINE_ROOT=/path/to/afire
./tools/generate-csharp-bindings.sh
```

Outputs (under **afire-sharp** `scripting/bindings/generated/Afire.Bindings/`):

| Artifact | Source |
|----------|--------|
| `Native.g.cs` | ClangSharp on `AfireInteropTypes.h` + `AfireInterop.h` |
| `Native.Interop.g.cs` | Companion P/Invoke for symbols ClangSharp misses |
| `Components/FromInterop/*.g.cs` | `ComponentMirrorCodegen` from interop manifest |
| `GameObject.ComponentAccess.g.cs` | `generate-csharp-component-registry.py` |
| `AfireComponentKind.g.cs` | Synced from `AfireInteropComponentKinds.h` |

Hand-maintained companions (not overwritten by ClangSharp): **`CppMirrors.g.cs`**, **`InteropPtr.cs`**, **`InteropUtf8.cs`**, occasional `*.Extensions.g.cs` (e.g. `ProceduralSoundPreset`, typed `QueuePreset`).

**CI:** Prefer workflows in **afire-sharp** that set `AFIRE_ENGINE_ROOT` to this engine tree.

## CMake targets (afire-sharp)

Configure and build from the **afire-sharp** repo root. See **[AFIRE_SHARP.md](AFIRE_SHARP.md)**.

| Option | Role |
|--------|------|
| `AFIRE_ENGINE_ROOT` | Path to this C++ engine checkout |
| `AFIRE_SHARP_BUILD_SCRIPT_HOST` | Build `AfireScriptHost` + CoreCLR bridge |

Targets: `AfireInterop`, `AfireBindingsBuild`, optional `AfireScriptHost`.

## Build & run

Prerequisites: **.NET 8 SDK**, **CMake ≥ 3.28**, Vulkan/GLFW (same as engine), sibling **afire** checkout.

### Command line (afire-sharp)

```bash
cmake -S ../afire-sharp -B ../afire-sharp/build \
  -DAFIRE_ENGINE_ROOT="$(pwd)" \
  -DAFIRE_SHARP_BUILD_SCRIPT_HOST=ON
cmake --build ../afire-sharp/build --target AfireScriptHost
```

Run from the **afire** repo root so `assets/` resolve; set `DYLD_LIBRARY_PATH` to `afire-sharp/build/native`:

```bash
DYLD_LIBRARY_PATH=../afire-sharp/build/native ../afire-sharp/build/native/AfireScriptHost
```

Explicit paths (from **afire-sharp** after `cmake --build build --target AfireHelloCsGameDebug`):

```bash
../afire-sharp/build/native/AfireScriptHost \
  ../afire-sharp/scripting/samples/HelloCsGame/bin/Debug/net8.0/HelloCsGame.runtimeconfig.json \
  ../afire-sharp/scripting/samples/HelloCsGame/bin/Debug/net8.0/HelloCsGame.dll
```

Optional entry override (default type/method: `HelloCsGame.GameEntry.Initialize`):

```bash
AfireScriptHost <runtimeconfig> <assembly.dll> <TypeName> <MethodName>
```

### Managed-only compile check

```bash
dotnet build /path/to/afire-sharp/scripting/samples/HelloCsGame/HelloCsGame.csproj -c Debug -p:NuGetAudit=false
```

Game libraries need **`GenerateRuntimeConfigurationFiles`** (see `HelloCsGame.csproj`) so hostfxr can load them.

## Writing a game

1. **Class library** `net8.0`, project reference **`Afire.Scripting`** (pulls in `Afire.Bindings`).
2. Subclass **`AfireGame`** or **`Game`** (same hooks as C++ `Afire::Game`). `AfireGame` adds `PlayBundledSound` / `PlayPresetSound`.
3. **Factory-only components** (terrain, directional light, sound cue, …): use `GameObject.AddTerrain()`, `AddDirectionalLight()`, `AddSoundCue()`, etc. in **`CppMirrors.g.cs`** — not `GetOrAdd*` (see registry `FACTORY_DENY`).
4. **Audio:** BGM via `context.TrySetBackgroundMusic("assets/audio/….wav", volume, loop: true)` / `ClearBackgroundMusic` (no managed `SoundEngine`). One-shots: `soundCue.QueueBundledClip(...)` or `QueuePreset(ProceduralSoundPreset.…)`; call `world.ProcessSoundCues(context)` each frame. Template helpers: `DemoAudio` in afire-template `AfireDemoFoundation`.
5. **Host entry** in your game assembly:

```csharp
// GameEntry.cs
[ModuleInitializer]
internal static void Register() => GameBootstrap.Factory = static () => new MyGame();

[UnmanagedCallersOnly]
public static int Initialize(IntPtr hostApiPtr) => ScriptHostEntry.InitializeCore(hostApiPtr);
```

6. Build Release; point `AfireScriptHost` at your `.runtimeconfig.json` + `.dll` (or pass custom `TypeName` / `MethodName`).

## Component surface (C#)

| Layer | Location |
|-------|----------|
| Enum parity | `AfireComponentKind.g.cs` ↔ `AfireInteropComponentKinds.h` |
| Full mirrors | `Components/FromInterop/*Component.g.cs` (from `afire_<prefix>_*`) |
| Handle stubs | `Components/Generated/` — only kinds **without** interop prefix yet (often empty) |
| `GameObject` accessors | `GameObject.ComponentAccess.g.cs` + `CppMirrors.g.cs` factories |
| Default add | `afire_object_get_or_add_default_component` + `GetOrAdd*` for allowed kinds |

**Coverage:** `python3 tools/scan-cpp-component-api.py` in **afire-sharp** → `scripting/bindings/binding-coverage.json`.

**Manual interop** (not driven by the component catalog): creation helpers `afire_object_add_terrain`, `afire_object_add_directional_light`, `afire_object_add_sound_cue`, platformer texture registration, physics queries, **`afire_world_run_gameplay_slice` / `afire_world_gameplay_*` / `afire_world_process_grid_nav_2d`** — in **afire-sharp** `native/include/afire/scripting/AfireInterop.h` and `AfireInterop*.cpp`.

## HelloCsGame (sample)

Minimal loop to validate bindings + host wiring:

- `OnAttach`: creates `CsPlayer`, transform, `SoundCue`, `GameState` → Playing.
- `OnUpdate`: **Space** queues `ProceduralSoundPreset.Jump`.

## PlatformerCsGame (sample)

Platformer-scope C# reference (≥ subset of C++ **`Platformer2DDemo`**): movement + grounding, gems, interact chest, canonical frame order. See afire-sharp `scripting/samples/PlatformerCsGame/README.md`.

## Full C# demo catalog (afire-template)

Sibling **[afire-template](https://github.com/hoihky/AfireGame-template)** `C#/` ports most AfireDemo modes (platformer, arcade atlases, WaterBody, BGM, …) plus a full **`C#/arpg`** game template. Status: `C#/DEMO_CATALOG.md`. Run: `./C#/tools/run-cs-demo.sh <Name>` with `AFIRE_ENGINE_ROOT` set.

**Done bar / deferred:** afire-sharp `docs/C_SHARP_API.md` (Forge/editor, async glTF callbacks, full 3D queries, save ABI out of scope for this milestone).

## Roadmap

- Hot reload / in-editor `dotnet build` (GUI roadmap E5).
- Broader header-driven ClangSharp (beyond `AfireInterop.h`).
- Remaining `binding-coverage.json` gaps — add catalog entries + regen (watch false negatives; see [BINDINGS_COVERAGE.md](BINDINGS_COVERAGE.md)).

Legacy **AfireNative** P/Invoke stack is removed; **`AfireInterop` + generated `Afire.Bindings`** replace it.
