# CLion — CMake profiles

## Profiles (from `CMakePresets.json`)

| Profile | Build directory | Use for |
|---------|-----------------|---------|
| **debug** | `cmake-build-debug/` | AfireDemo, AfireEditor (`AFIRE_BUILD_GAMEPLAY=ON`) |
| **editor-debug** | `cmake-build-editor/` | AfireEditor only — shared `libAfireEngine.dylib`, no demos |

## Enable `editor-debug` in CLion

1. **Settings → Build, Execution, Deployment → CMake**
2. Enable **Load CMake presets from CMakePresets.json** (if not already on)
3. You should see **editor-debug** in the profile list (also seeded via `.idea/cmake.xml`)
4. **Tools → CMake → Reload CMake Project**
5. Select profile **editor-debug** in the CMake tool window, build **AfireEditor**
6. Run **AfireEditor (editor-debug)** from `.run/AfireEditor.editor-debug.run.xml`

Executable: `cmake-build-editor/afire_editor/AfireEditor`

`DYLD_LIBRARY_PATH` must include `cmake-build-editor/` (set in the run config).

## Manual CMake options (editor-debug)

If not using presets, create a profile with build directory `cmake-build-editor` and options:

```
-DAFIRE_BUILD_ENGINE_SHARED=ON
-DAFIRE_BUILD_ENGINE_DEMOS=OFF
-DAFIRE_BUILD_EDITOR=ON
-DAFIRE_BUILD_AFIRE_EDITOR=ON
-DAFIRE_BUILD_DEMO=OFF
```

## C# scripting

Open the sibling **afire-sharp** project in CLion (or a second window). See [`AFIRE_SHARP.md`](AFIRE_SHARP.md) and [`CSHARP_SCRIPTING.md`](CSHARP_SCRIPTING.md).
