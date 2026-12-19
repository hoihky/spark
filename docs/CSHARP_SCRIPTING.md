# C# interop (ClangSharp + SparkInterop)

> **Repository split:** Build interop, bindings, and `SparkScriptHost` from the **[spark-sharp](SPARK_SHARP.md)** sibling repo. This document describes the architecture; paths below refer to **spark-sharp** unless noted.

Spark exposes a stable **C ABI** (`SparkInterop`) for managed games, editors, and tools. C# P/Invoke and component mirrors are **generated** from `native/include/spark/scripting/SparkInterop.h` (and generated component bindings) via **ClangSharp** and **ComponentMirrorCodegen**. Component headers are read from the **spark** engine tree (`SPARK_ENGINE_ROOT`).

## Repository layout (spark-sharp)

| Path | Role |
|------|------|
| `scripting/bindings/generated/Spark.Bindings/` | Generated + companion C# (`Native.g.cs`, `Components/FromInterop/*.g.cs`, `CppMirrors.g.cs`, …) |
| `scripting/bindings/generator/` | `Spark.Bindings.Generator` (ClangSharp + mirror codegen) |
| `scripting/Spark.Scripting/` | Thin SDK: `ScriptHostEntry`, `GameBootstrap`, `SparkGame` helpers |
| `scripting/samples/HelloCsGame/` | Minimal sample DLL wired to `SparkScriptHost` |
| `scripting/samples/PlatformerCsGame/` | Platformer-scope reference (physics → gameplay slice → interact → lit) |
| `native/` | `SparkInterop`, optional `SparkScriptHost`, CoreCLR bridge sources |
| `cmake/DotNetHost.cmake` | Locates SDK **nethost** when building the host |

Native implementation: `native/src/spark/scripting/SparkInterop*.cpp`, `SparkScriptHost.cpp`, `CoreClrHost.cpp`, `ManagedGameBridge.cpp` (paths may vary slightly by branch; see spark-sharp `CMakeLists.txt`).

## Architecture

```mermaid
flowchart LR
  subgraph native [Native C++]
    Host[SparkScriptHost]
    Engine[Engine + Vulkan]
    Interop[SparkInterop C ABI]
    Host --> Engine
    Host --> Interop
    Engine --> Interop
  end
  subgraph managed [.NET 8]
    Entry[GameEntry / ScriptHostEntry]
    Game[YourGame : Game]
    Bindings[Spark.Bindings]
    Entry --> Game
    Game --> Bindings
  end
  Host -->|hostfxr| Entry
  Bindings -->|DllImport| Interop
```

| Piece | Role |
|-------|------|
| **SparkScriptHost** | Executable: **nethost** → **hostfxr** → game `.dll` → `Engine::Run()` with `ManagedGameBridge` |
| **SparkInterop** | Shared library: stable `spark_*` exports backed by C++ engine types |
| **Spark.Bindings.Generator** | ClangSharp → `Native.g.cs`; **ComponentMirrorCodegen** → `Components/FromInterop/*.g.cs` |
| **Spark.Scripting** | `ScriptHostEntry.Initialize`, `GameBootstrap`, optional `SparkGame` base |
| **HelloCsGame** | Minimal sample (`HelloGame` + `GameEntry`) — compile-check and host smoke test |
| **PlatformerCsGame** | Platformer-scope C# reference — `RunGameplaySlice` / `Gameplay.InteractPress` / lit submit |

## One-to-one C++ ↔ C# mapping

| C++ | C# |
|-----|-----|
| `Spark::FrameTiming` | `Spark.Bindings.FrameTiming` |
| `Spark::IGame` / `Spark::Game` | `Spark.Bindings.IGame` / `Game` |
| `Spark::IEngineContext` / `IInput` | `Spark.Bindings.IEngineContext` / `IInput` |
| `Spark::Scene` / `GameWorld` / `GameObject` | Same names under `Spark.Bindings` |
| `Spark::WorldAssets` / `world.Assets()` | `Spark.Bindings.WorldAssets` / `GameWorld.Assets` (asset load, pump, register) |
| `ComponentKind` | `SparkComponentKind` — must match `GameComponent.hpp` via `SparkInteropComponentKinds.h` |

Virtual gameplay APIs are mirrored as C# types that call `spark_*`. Structs/enums in `SparkInteropTypes.h` are emitted by ClangSharp with sequential layout.

**Pipeline details:** **[COMPONENT_SCRIPT_CODEGEN.md](COMPONENT_SCRIPT_CODEGEN.md)** (component script catalog, manifest, registry, coverage).

### Regenerate bindings

```bash
cd /path/to/spark-sharp
dotnet tool restore   # once, uses .config/dotnet-tools.json
export SPARK_ENGINE_ROOT=/path/to/spark
./tools/generate-csharp-bindings.sh
```

Outputs (under **spark-sharp** `scripting/bindings/generated/Spark.Bindings/`):

| Artifact | Source |
|----------|--------|
| `Native.g.cs` | ClangSharp on `SparkInteropTypes.h` + `SparkInterop.h` |
| `Native.Interop.g.cs` | Companion P/Invoke for symbols ClangSharp misses |
| `Components/FromInterop/*.g.cs` | `ComponentMirrorCodegen` from interop manifest |
| `GameObject.ComponentAccess.g.cs` | `generate-csharp-component-registry.py` |
| `SparkComponentKind.g.cs` | Synced from `SparkInteropComponentKinds.h` |

Hand-maintained companions (not overwritten by ClangSharp): **`CppMirrors.g.cs`**, **`InteropPtr.cs`**, **`InteropUtf8.cs`**, occasional `*.Extensions.g.cs` (e.g. `ProceduralSoundPreset`, typed `QueuePreset`).

**CI:** Prefer workflows in **spark-sharp** that set `SPARK_ENGINE_ROOT` to this engine tree.

## CMake targets (spark-sharp)

Configure and build from the **spark-sharp** repo root. See **[SPARK_SHARP.md](SPARK_SHARP.md)**.

| Option | Role |
|--------|------|
| `SPARK_ENGINE_ROOT` | Path to this C++ engine checkout |
| `SPARK_SHARP_BUILD_SCRIPT_HOST` | Build `SparkScriptHost` + CoreCLR bridge |

Targets: `SparkInterop`, `SparkBindingsBuild`, optional `SparkScriptHost`.

## Build & run

Prerequisites: **.NET 8 SDK**, **CMake ≥ 3.28**, Vulkan/GLFW (same as engine), sibling **spark** checkout.

### Command line (spark-sharp)

```bash
cmake -S ../spark-sharp -B ../spark-sharp/build \
  -DSPARK_ENGINE_ROOT="$(pwd)" \
  -DSPARK_SHARP_BUILD_SCRIPT_HOST=ON
cmake --build ../spark-sharp/build --target SparkScriptHost
```

Run from the **spark** repo root so `assets/` resolve; set `DYLD_LIBRARY_PATH` to `spark-sharp/build/native`:

```bash
DYLD_LIBRARY_PATH=../spark-sharp/build/native ../spark-sharp/build/native/SparkScriptHost
```

Explicit paths (from **spark-sharp** after `cmake --build build --target SparkHelloCsGameDebug`):

```bash
../spark-sharp/build/native/SparkScriptHost \
  ../spark-sharp/scripting/samples/HelloCsGame/bin/Debug/net8.0/HelloCsGame.runtimeconfig.json \
  ../spark-sharp/scripting/samples/HelloCsGame/bin/Debug/net8.0/HelloCsGame.dll
```

Optional entry override (default type/method: `HelloCsGame.GameEntry.Initialize`):

```bash
SparkScriptHost <runtimeconfig> <assembly.dll> <TypeName> <MethodName>
```

### Managed-only compile check

```bash
dotnet build /path/to/spark-sharp/scripting/samples/HelloCsGame/HelloCsGame.csproj -c Debug -p:NuGetAudit=false
```

Game libraries need **`GenerateRuntimeConfigurationFiles`** (see `HelloCsGame.csproj`) so hostfxr can load them.

## Writing a game

1. **Class library** `net8.0`, project reference **`Spark.Scripting`** (pulls in `Spark.Bindings`).
2. Subclass **`SparkGame`** or **`Game`** (same hooks as C++ `Spark::Game`). `SparkGame` adds `PlayBundledSound` / `PlayPresetSound`.
3. **Factory-only components** (terrain, directional light, sound cue, …): use `GameObject.AddTerrain()`, `AddDirectionalLight()`, `AddSoundCue()`, etc. in **`CppMirrors.g.cs`** — not `GetOrAdd*` (see registry `FACTORY_DENY`).
4. **Audio:** BGM via `context.TrySetBackgroundMusic("assets/audio/….wav", volume, loop: true)` / `ClearBackgroundMusic` (no managed `SoundEngine`). One-shots: `soundCue.QueueBundledClip(...)` or `QueuePreset(ProceduralSoundPreset.…)`; call `world.ProcessSoundCues(context)` each frame. Template helpers: `DemoAudio` in spark-template `SparkDemoFoundation`.
5. **Host entry** in your game assembly:

```csharp
// GameEntry.cs
[ModuleInitializer]
internal static void Register() => GameBootstrap.Factory = static () => new MyGame();

[UnmanagedCallersOnly]
public static int Initialize(IntPtr hostApiPtr) => ScriptHostEntry.InitializeCore(hostApiPtr);
```

6. Build Release; point `SparkScriptHost` at your `.runtimeconfig.json` + `.dll` (or pass custom `TypeName` / `MethodName`).

## Component surface (C#)

| Layer | Location |
|-------|----------|
| Enum parity | `SparkComponentKind.g.cs` ↔ `SparkInteropComponentKinds.h` |
| Full mirrors | `Components/FromInterop/*Component.g.cs` (from `spark_<prefix>_*`) |
| Handle stubs | `Components/Generated/` — only kinds **without** interop prefix yet (often empty) |
| `GameObject` accessors | `GameObject.ComponentAccess.g.cs` + `CppMirrors.g.cs` factories |
| Default add | `spark_object_get_or_add_default_component` + `GetOrAdd*` for allowed kinds |

**Coverage:** `python3 tools/scan-cpp-component-api.py` in **spark-sharp** → `scripting/bindings/binding-coverage.json`.

**Manual interop** (not driven by the component catalog): creation helpers `spark_object_add_terrain`, `spark_object_add_directional_light`, `spark_object_add_sound_cue`, platformer texture registration, physics queries, **`spark_world_run_gameplay_slice` / `spark_world_gameplay_*` / `spark_world_process_grid_nav_2d`** — in **spark-sharp** `native/include/spark/scripting/SparkInterop.h` and `SparkInterop*.cpp`.

## HelloCsGame (sample)

Minimal loop to validate bindings + host wiring:

- `OnAttach`: creates `CsPlayer`, transform, `SoundCue`, `GameState` → Playing.
- `OnUpdate`: **Space** queues `ProceduralSoundPreset.Jump`.

## PlatformerCsGame (sample)

Platformer-scope C# reference (≥ subset of C++ **`Platformer2DDemo`**): movement + grounding, gems, interact chest, canonical frame order. See spark-sharp `scripting/samples/PlatformerCsGame/README.md`.

## Full C# demo catalog (spark-template)

Sibling **[spark-template](https://github.com/hoihky/spark-template)** `C#/` ports most SparkDemo modes (platformer, arcade atlases, WaterBody, BGM, …) plus a full **`C#/arpg`** game template. Status: `C#/DEMO_CATALOG.md`. Run: `./C#/tools/run-cs-demo.sh <Name>` with `SPARK_ENGINE_ROOT` set.

**Done bar / deferred:** spark-sharp `docs/C_SHARP_API.md` (Forge/editor, async glTF callbacks, full 3D queries, save ABI out of scope for this milestone).

## Roadmap

- Hot reload / in-editor `dotnet build` (GUI roadmap E5).
- Broader header-driven ClangSharp (beyond `SparkInterop.h`).
- Remaining `binding-coverage.json` gaps — add catalog entries + regen (watch false negatives; see [BINDINGS_COVERAGE.md](BINDINGS_COVERAGE.md)).

Legacy **SparkNative** P/Invoke stack is removed; **`SparkInterop` + generated `Spark.Bindings`** replace it.
