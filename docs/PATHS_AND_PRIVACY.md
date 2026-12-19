# Paths and privacy (contributors)

## Do not commit

| Artifact | Why |
|----------|-----|
| `build/`, `cmake-build-*`, `_deps/` | CMake outputs embed **absolute paths** to this machine |
| `**/bin/`, `**/obj/` | MSBuild / NuGet files often contain **home directory** paths |
| `.env`, keys, `credentials.json` | Secrets |
| `compile_commands.json`, `*FileListAbsolute.txt` | Tooling dumps with full paths |

These are listed in **`.gitignore`**.

## Scene submit docs

Interop and factoring notes use the same placeholder paths as build scripts: [SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md](SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md), [CSHARP_SCENE_SUBMIT_SYNC.md](CSHARP_SCENE_SUBMIT_SYNC.md).

## Source and scripts (conventions)

- **CMake / presets** use `${sourceDir}`, `CMAKE_BINARY_DIR`, and `$ENV{VULKAN_SDK}` — no hardcoded user paths in committed `CMakeLists.txt` / `cmake/*.cmake`.
- **`configure_file` → `include/afire/config.hpp`** (under the build directory only) expands absolute paths for local runs (`AFIRE_ASSETS_DIR`, fonts, HDRI). Those strings also appear in binaries — do not treat them as shareable artifacts.
- **SPIRV-Reflect** (tests) copies `spirv_reflect.c` from the Vulkan SDK into `_deps/afire_spirv_reflect` under the build tree so Ninja/`compile_commands.json` do not reference `$HOME/VulkanSDK`.
- **Python** resolves repo roots via `Path(__file__).resolve()` (e.g. `docs/site/build-docs.py`, afire-sharp `tools/afire_sharp_paths.py`).
- **Shell** uses `$(dirname "$0")` and **`AFIRE_ENGINE_ROOT`** / **`AFIRE_SHARP_ROOT`** for sibling checkouts.
- **Docs** use placeholders like `/path/to/afire`, not real home directories. Regenerate HTML with `python3 docs/site/build-docs.py` and `python3 docs/programming-guide/rebuild-site.py` — do not hand-edit paths inside `docs/site/` or `docs/programming-guide/site/`.
- **`check-paths-privacy.sh`** scans tracked sources (not generated `docs/site/` or `docs/programming-guide/site/` trees) for `/Users/`, `/home/…/`, and naive secret patterns.
- **C# interop** lives in **[afire-sharp](../docs/AFIRE_SHARP.md)**; see also [afire-sharp `docs/PATHS_AND_PRIVACY.md`](https://github.com/hoihky/AfireGame-sharp/blob/main/docs/PATHS_AND_PRIVACY.md) when working in that repo.

## Before pushing

```bash
./tools/check-paths-privacy.sh
git status   # no build trees, bin/, obj/, or IDE workspace.xml
```

Optional manual scan:

```bash
git grep -E '/Users/|/home/|\\\\Users\\\\' -- ':!build' ':!cmake-build-*' ':!**/obj/**' ':!**/bin/**'
```

If build artifacts were committed, remove them from the index (`git rm -r --cached …`) and rotate any exposed secrets.
