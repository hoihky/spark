# Building and Running

Afire builds as a **CMake superproject**: the engine library (`AfireEngine`), optional tests, and **AfireDemo** launcher. C\# and Python hosts live in sibling repositories but consume the same installed headers and `AFIRE_BUILD_ASSETS_DIR`.

## Requirements

| Tool | Version |
|------|---------|
| CMake | ≥ 3.28 |
| C++ | C++23 |
| Vulkan SDK | Shader compilation at configure/build |
| Network | First configure may fetch GLFW, fonts, glTF samples |

macOS: MoltenVK via the Vulkan SDK. Linux/Windows: install the LunarG SDK and ensure `glslc` is on `PATH`.

## Concept: build the engine + AfireDemo

### Shell (all platforms)

```bash
cd /path/to/afire
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/AfireDemo
```

Debug iteration:

```bash
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug -j
./build-debug/AfireDemo
```

### C++

Your game target links `AfireEngine` (see below). No separate step beyond CMake.

### C\#

From **afire-sharp** (engine path required):

```bash
cd ../afire-sharp
cmake --preset debug -DAFIRE_ENGINE_ROOT="$(cd ../afire && pwd)"
cmake --build build --target AfireInterop AfireScriptHost AfireRunHelloCsGameDebug
```

Details: [AFIRE_SHARP.md](../../../AFIRE_SHARP.md), afire-sharp `README.md`.

### Python

Build **afire** first, then **afire-python** against the same `AFIRE_ENGINE_ROOT`. Run samples:

```bash
cd ../afire-python
# follow afire-python README for cmake preset + pip install -e .
python -m afire samples.hello_game
```

## CMake options (selected)

| Option | Default | Effect |
|--------|---------|--------|
| `AFIRE_BUILD_DEMO` | ON | Builds `AfireDemo` launcher |
| `AFIRE_ENABLE_IMGUI` | ON | Dear ImGui + Vulkan/GLFW backends |
| `AFIRE_BUILD_GAMEPLAY` | ON | `AfireGameplay` kit linked by demos |
| `AFIRE_BUILD_TESTS` | OFF | Unit tests (`ctest`) |
| `AFIRE_FETCHCONTENT_FAST_RECONFIGURE` | ON | Skip FetchContent network/update checks when deps are already populated (faster IDE reload) |

With `AFIRE_BUILD_TESTS=ON`, gtest registration uses **PRE_TEST** discovery so CMake configure does not run `AfirePhysicsTests` up front (configure stays near ~1s instead of ~60–90s). The first `ctest` or IDE test run discovers cases from the built binary.

Disable ImGui for shipping builds without tools:

```bash
cmake -S . -B build -DAFIRE_ENABLE_IMGUI=OFF
```

## Generated config

`build/include/afire/config.hpp` defines runtime paths:

- `AFIRE_BUILD_ASSETS_DIR` — content root at run time
- `AFIRE_UI_FONT_PATH` — bundled Roboto paths
- `AFIRE_ENABLE_IMGUI` — `0` or `1`

### C++

```cpp
#include "afire/config.hpp"
Utf8String path(AFIRE_BUILD_ASSETS_DIR);
path.AppendUtf8("/fonts/Roboto-Regular.ttf");
```

### C\#

```csharp
// AfireScriptHost sets asset roots from native bootstrap; use relative keys under assets/.
world.Assets.RegisterTextureFromFile("ui/icon", "assets/sprites/icon.png");
```

### Python

```python
# Paths resolve relative to engine asset dir when using keys like "sprites/foo.png"
world.load_texture("assets/sprites/player.png", key="game/player")
```

## Concept: your own C++ executable

```cmake
add_executable(MyGame src/main.cpp src/MyGame.cpp)
target_link_libraries(MyGame PRIVATE AfireEngine)
target_compile_features(MyGame PRIVATE cxx_std_23)
```

Mirror `src/afire/demo/Platformer2DDemo` for 2D or `CharacterCameraDemo` for 3D — both show correct physics order and render submit.

### C++

```cpp
#include "afire/engine/Engine.hpp"

int main() {
    Afire::Engine engine(Afire::Engine::NewGame<MyGame>());
    engine.Run();
    return 0;
}
```

### C\#

Managed entry is `AfireScriptHost` loading your `Game` subclass — see afire-sharp template project.

### Python

```python
from afire.host import run_game
from my_game import MyGame

run_game(MyGame())
```

## Regenerate script bindings

After adding or changing components in the engine, refresh the catalog in **afire-sharp**:

```bash
export AFIRE_ENGINE_ROOT=/path/to/afire
cd /path/to/afire-sharp
./tools/generate-csharp-bindings.sh
```

Python interop is regenerated from the same catalog in **afire-python** (see its README).

## AfireDemo built-in scenes (selected)

| # | Scene | Highlights |
|---|--------|------------|
| 6 | 2D platformer | Kenney tiles, character FSM, semantic input |
| 12 | Match-3 | `Camera2D` + grid pick |
| 19 | Tilemap showcase | Layers, autotile, pathfinding, TMX **L** |
| 20 | Dear ImGui | Docking tool UI |
| 21 | glTF PBR | `DamagedHelmet.glb`, HDR IBL |
| 29 | Physics 3D | CC, CCD, triggers, replay **P** |

Full list: `DemoCatalog` in `include/afire/demo/DemoCatalog.hpp`.

## Shell shortcuts (global in AfireDemo)

| Key | Action |
|-----|--------|
| **TAB** | Return to launcher |
| **H** | Toggle help overlay |
| **F3** | Toggle FPS overlay |
| **F9** | Video recording |
| **F12** | PNG screenshot to `assets/screenshots/` |

Details: [Debugging and diagnostics](14-debugging-and-diagnostics.md).

## Troubleshooting

| Issue | Fix |
|-------|-----|
| Missing assets at runtime | Run from build dir or set cwd so `AFIRE_BUILD_ASSETS_DIR` resolves |
| Vulkan instance fail | Install SDK; update GPU drivers |
| C\# host can't find engine | Pass `-DAFIRE_ENGINE_ROOT` at afire-sharp configure |
| Script method missing | Regenerate bindings; confirm component in catalog |

Next: [The Engine Loop](04-engine-loop.md).
