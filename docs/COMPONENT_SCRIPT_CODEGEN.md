# Component script bindings — architecture

> **Repository split:** Interop implementation, generated bindings, and all tools live in **[afire-sharp](AFIRE_SHARP.md)**. Scriptable component APIs are declared in **afire-sharp** `scripting/bindings/component-script-catalog.json`. Engine `*Component.hpp` files hold the C++ implementations.

C# cannot call C++ `GameComponent` methods directly. The pipeline treats **`native/include/afire/scripting/AfireInterop.h`** (in **afire-sharp**) as the scriptable contract (stable C ABI). The **component script catalog** is the source of truth for which methods get C thunks; C++ headers must implement those members.

```mermaid
flowchart TB
  subgraph cpp [C++ engine + afire-sharp native]
    HPP["afire/include *Component.hpp"]
    Catalog["component-script-catalog.json"]
    InteropH["AfireInterop.h afire_* exports"]
    InteropCpp["AfireInterop*.cpp thunks"]
    Catalog -->|"afire_script_bindgen.py"| BindGen["AfireInteropComponentBindings.generated.*"]
    HPP -->|"validate + member lookup"| Catalog
    BindGen --> InteropCpp
    HPP -->|"manual thunks (asset keys, Add* factories)"| InteropCpp
    InteropCpp --> InteropH
  end
  subgraph gen [.NET in afire-sharp]
    Clang["ClangSharpPInvokeGenerator"]
    Mirror["ComponentMirrorCodegen"]
    Reg["generate-csharp-component-registry.py"]
    PInvoke["generate_native_pinvoke_companion.py"]
    Clang --> Native["Native.g.cs"]
    PInvoke --> Companion["Native.Interop.g.cs"]
    InteropH --> Mirror
    Mirror --> CS["Components/FromInterop/*.g.cs"]
    Reg --> Access["GameObject.ComponentAccess.g.cs"]
    Reg --> Factory["AfireInteropComponentFactory.generated.cpp"]
  end
  subgraph scan [Coverage]
    Scan["scan-cpp-component-api.py"]
    HPP --> Scan
    Scan --> Cov["binding-coverage.json"]
    InteropH --> Cov
  end
  Native --> Bindings["Afire.Bindings"]
  Companion --> Bindings
  CS --> Bindings
  Access --> Bindings
```

## Layers

| Layer | Artifact | Role |
|-------|----------|------|
| 1 | `AfireInterop.h` + `AfireInterop*.cpp` | C ABI mirroring scriptable C++ surface (**afire-sharp** `native/`) |
| 1b | `AfireInteropComponentBindings.generated.h/.cpp` | Auto thunks from **`component-script-catalog.json`** |
| 2 | `Native.g.cs` + `Native.Interop.g.cs` | `DllImport` declarations (ClangSharp + companion) |
| 3 | `Components/FromInterop/*.g.cs` | Usable C# types from `afire_<prefix>_*` grouping |
| 4 | `Components/Generated/*` | Handle-only stubs when **no** `afire_<prefix>_` group exists yet |
| 5 | Generated glue | `GameObject.ComponentAccess.g.cs`, `AfireComponentKind.g.cs`, C++ default-add factory |

**Ergonomics (hand-maintained):** `CppMirrors.g.cs` (`Game`, `GameWorld`, `GameObject` `Add*` helpers), `InteropPtr.cs`, `InteropUtf8.cs`, small `*.Extensions.g.cs` files for enums/overloads.

## Naming convention

Interop functions use **`afire_<componentPrefix>_<verb>`**:

- `afire_transform_get_translation` / `afire_transform_set_translation` → `TransformComponent.Translation`
- `afire_sound_cue_queue_bundled_clip` → `SoundCueComponent.QueueBundledClip` (UTF-8 path)
- Irregular prefixes live in `scripting/bindings/afire-interop-bindings.json` (**afire-sharp**, from `generate_interop_manifest.py`).

**Creation vs get-or-add:** Some kinds are denied in `generate-csharp-component-registry.py` (`FACTORY_DENY`) because C++ needs extra constructor args. Expose **`afire_object_add_*`** in `AfireInterop.h` and mirror as `GameObject.AddTerrain()`, `AddSoundCue()`, etc. in `CppMirrors.g.cs`.

## Regenerate (full stack)

From the **afire-sharp** repository root:

```bash
export AFIRE_ENGINE_ROOT=/path/to/afire
./tools/generate-csharp-bindings.sh
```

This runs, in order:

1. `validate_component_script_catalog.py` → `afire_script_bindgen.py`
2. `generate_interop_manifest.py` → `afire-interop-bindings.json`
3. `dotnet run` → **Afire.Bindings.Generator** (ClangSharp + mirrors)
4. `sync-component-kind-bindings.sh`
5. `scan-cpp-component-api.py` → `binding-coverage.json`
6. `generate_native_pinvoke_companion.py`
7. `generate-csharp-component-registry.py`

See **afire-sharp** `scripting/bindings/COMPONENT_SCRIPT_CATALOG.md` for catalog editing.

CMake also runs `afire_script_bindgen.py` when building **`AfireInterop`** in afire-sharp (`AfireInteropBindingsCodegen` target).

## Closing gaps (C++ → interop)

1. Run `python3 tools/scan-cpp-component-api.py` (afire-sharp) and open `scripting/bindings/binding-coverage.json`.
2. Add the method to **`component-script-catalog.json`** (suffix + C++ `member` name), implement it on the component in **this** repo, then validate and bindgen (or `./tools/generate-csharp-bindings.sh` in afire-sharp).
3. Ensure new symbols are not duplicated in manual `AfireInterop.h` (bindgen skips existing names).
4. Re-run `./tools/generate-csharp-bindings.sh` in **afire-sharp**.

`skipMirrorCodegenClasses` in `generate_interop_manifest.py` is for APIs that need custom C# (e.g. `AnimationEventReceiverComponent` callbacks).

## Managed host (optional)

Build **`AfireScriptHost`** from **afire-sharp** (`AFIRE_SHARP_BUILD_SCRIPT_HOST=ON`). It loads a game `.dll` and registers managed `Game` callbacks via `ScriptHostEntry` (`Afire.Scripting`). See **[CSHARP_SCRIPTING.md](CSHARP_SCRIPTING.md)** and **[AFIRE_SHARP.md](AFIRE_SHARP.md)**.

## Related docs

| Doc | Topic |
|-----|--------|
| [AFIRE_SHARP.md](AFIRE_SHARP.md) | Sibling repo, CMake presets, run HelloCsGame |
| [CSHARP_SCRIPTING.md](CSHARP_SCRIPTING.md) | Architecture, debugging, game authoring |
