# AfireSharp (C# bindings)

C# scripting, **AfireInterop**, and generated **Afire.Bindings** live in a separate repository:

**[afire-sharp](https://github.com/hoihky/AfireGame-sharp)** — sibling repository next to this engine tree (convention: `../afire-sharp`). Intro: [afire-sharp `docs/index.html`](https://github.com/hoihky/AfireGame-sharp/blob/main/docs/index.html).

Scriptable component APIs are listed in **afire-sharp** `scripting/bindings/component-script-catalog.json` (not in engine headers).

## Build interop

```bash
cd ../afire-sharp
cmake --preset debug -DAFIRE_ENGINE_ROOT="$(pwd)/../afire"   # from engine dir: -DAFIRE_ENGINE_ROOT="$(pwd)"
cmake --build build --target AfireInterop AfireScriptHost AfireRunHelloCsGameDebug
```

See **afire-sharp/README.md** (debugging C# with VS Code / Rider / CLion).

## Regenerate C# API

From **afire-sharp**:

```bash
export AFIRE_ENGINE_ROOT=/path/to/afire
./tools/generate-csharp-bindings.sh
```

Architecture notes remain in this repo: [**CSHARP_SCRIPTING.md**](CSHARP_SCRIPTING.md). Day-to-day build/debug: **afire-sharp/README.md**.

**Consumer demos / ARPG:** sibling [**afire-template**](https://github.com/hoihky/AfireGame-template) `C#/` (class libs → AfireScriptHost). Catalog: `C#/DEMO_CATALOG.md`.

**Lit render API:** [LIT_RENDER_API.md](LIT_RENDER_API.md) — use `world.Rendering().SubmitLit*` (C#: `world.Rendering.SubmitLit*`). **Scene submit parity:** [CSHARP_SCENE_SUBMIT_SYNC.md](CSHARP_SCENE_SUBMIT_SYNC.md). **Factoring:** [SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md](SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md).
