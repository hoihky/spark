# AfireForge (ForgeLang procedural modeling)

AfireForge lets AI agents and tools emit **ForgeLang** scripts. The engine evaluates them deterministically, writes glTF 2.0 `.glb` files, and loads them through `WorldAssets` / `GltfAssetBinder` as rigid or **skinned** assets (materials + skeleton + clips).

Language reference: [`docs/forge/forge-lang.md`](../../forge/forge-lang.md) · AI prompt card: [`docs/forge/ai-system-prompt.md`](../../forge/ai-system-prompt.md) · Roadmap: [`FORGE_ROADMAP.md`](../../FORGE_ROADMAP.md).

## Status

| | |
|--|--|
| **Done (v1.1)** | Manifold CSG (`carve`/`keep`), `paint()` + UV projectors, `coat`, rigid/skinned glTF, `ForgeCompileToGlb`, `ForgeModelingSubsystem` + `Pump`, **Passthrough** provider, tests in `tests/forge/ForgeLangTest.cpp`, demo **#33** |
| **Next** | Real HTTPS cloud provider, editor Forge panel, clip library, multi-material exports, local LLM provider — see [`FORGE_ROADMAP.md`](../../FORGE_ROADMAP.md) |

## Pipeline

1. **Provider** (`IForgePromptProvider`) — text/image → ForgeLang (**Passthrough** shipped; **HttpCloud** = interface + offline template; **LocalLlm** stub unless `AFIRE_ENABLE_FORGE_LOCAL_LLM`)
2. **Parse / evaluate** — `ForgeCompile` → `ForgeScene`
3. **Write** — `GltfBinaryWriter` / `ForgeCompileToGlb`
4. **Load** — `TryLoadGltf` / `TryLoadSkinnedGltf` → `Register*` → optional spawn via `ForgeModelingSubsystem`

## C++ API

```cpp
#include "afire/forge/Forge.hpp"

// Sync: script → .glb
Afire::ForgeCompileResult r = Afire::ForgeCompileToGlb(script, "out/prop.glb");

// Subsystem: register + spawn
Afire::ForgeModelingSubsystem forge;
Afire::ForgeBuildResult built = forge.BuildFromScript(
        world,
        script,
        "forge/prop",
        Afire::ForgeBuildFlags::Spawn);

// Prompt path (Passthrough by default; swap provider for cloud/local)
Afire::ForgePrompt prompt;
prompt.text = Afire::Utf8String("metal mounting plate with four holes");
forge.SetPromptProvider(
        Afire::UniquePtr<Afire::IForgePromptProvider>(
                Afire::MakeUnique<Afire::HttpCloudForgeProvider>().Release()));
built = forge.BuildFromPrompt(world, prompt, "forge/from_prompt", Afire::ForgeBuildFlags::Spawn);
```

## Async Pump

```cpp
Afire::ForgeBuildRequest req;
req.script = Afire::Utf8String(script);
req.cacheKey = Afire::Utf8String("forge/queued");
req.flags = Afire::ForgeBuildFlags::Spawn;
forge.RequestBuild(Afire::MoveTemp(req));
forge.Pump(world);  // main thread: write, load, register, spawn
```

## Tests

`tests/forge/ForgeLangTest.cpp` covers parse, Manifold CSG carve/flange, `paint()` albedo embed round-trip, rigid/skinned glb, skin weights, providers, and subsystem pump.

### Materials and CSG notes

- **`fuse`/`join`**: vertex concat (good for characters).
- **`carve`/`keep`**: Manifold mesh booleans (watertight holes/intersections).
- **`paint(path)`**: allowlisted texture under asset roots; albedo is embedded in the `.glb` as `baseColorTexture`. Pair with `uv_box` / `uv_cyl` / `uv_sphere`.
