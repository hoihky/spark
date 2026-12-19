# CLion run configurations

## CMake profiles

| Profile | Build dir | Targets |
|---------|-----------|---------|
| **debug** | `cmake-build-debug/` | AfireDemo, AfireEditor (`AFIRE_BUILD_GAMEPLAY=ON`) |
| **editor-debug** | `cmake-build-editor/` | AfireEditor + shared AfireEngine (slim, no demos) |

Enable presets: **Settings → CMake → Load CMake presets**. Repo also ships `.idea/cmake.xml` with both profiles.

If **editor-debug** is missing: **Tools → CMake → Reload CMake Project**, or re-open the project.

## AfireEditor

Runs the Afire game editor (`afire_editor/`).

| Run configuration | CMake profile | Build directory |
|-------------------|---------------|-----------------|
| **AfireEditor** | `Debug` (default) | `cmake-build-debug/` |
| **AfireEditor (editor-debug)** | `editor-debug` preset | `cmake-build-editor/` |

**Red cross on the run config?** CLion cannot resolve the executable for the active CMake profile:

1. **Tools → CMake → Reload CMake Project**
2. Build **AfireEditor** once (CMake tool window)
3. **Run → Edit Configurations → AfireEditor** — **Target** = `AfireEditor`, **CMake profile** must match (`Debug` vs `editor-debug`)
4. Or delete the broken config and **+ → CMake Application**, pick **AfireEditor** from the target dropdown

For **editor-debug** (shared `libAfireEngine.dylib`), use **AfireEditor (editor-debug)**.

Executable: `cmake-build-debug/afire_editor/AfireEditor` or `cmake-build-editor/afire_editor/AfireEditor`.

## C# / AfireScriptHost

Build and run **HelloCsGame** from the sibling **[afire-sharp](../docs/AFIRE_SHARP.md)** repository (`AfireScriptHost`, `AfireInterop`). This engine tree no longer contains `scripting/` or interop CMake options.
