# SparkSharp (C# bindings)

C# scripting, **SparkInterop**, and generated **Spark.Bindings** live in a separate repository:

**[spark-sharp](https://github.com/hoihky/spark-sharp)** — sibling repository next to this engine tree (convention: `../spark-sharp`). Intro: [spark-sharp `docs/index.html`](https://github.com/hoihky/spark-sharp/blob/main/docs/index.html).

Scriptable component APIs are listed in **spark-sharp** `scripting/bindings/component-script-catalog.json` (not in engine headers).

## Build interop

```bash
cd ../spark-sharp
cmake --preset debug -DSPARK_ENGINE_ROOT="$(pwd)/../spark"   # from engine dir: -DSPARK_ENGINE_ROOT="$(pwd)"
cmake --build build --target SparkInterop SparkScriptHost SparkRunHelloCsGameDebug
```

See **spark-sharp/README.md** (debugging C# with VS Code / Rider / CLion).

## Regenerate C# API

From **spark-sharp**:

```bash
export SPARK_ENGINE_ROOT=/path/to/spark
./tools/generate-csharp-bindings.sh
```

Architecture notes remain in this repo: [**CSHARP_SCRIPTING.md**](CSHARP_SCRIPTING.md). Day-to-day build/debug: **spark-sharp/README.md**.

**Consumer demos / ARPG:** sibling [**spark-template**](https://github.com/hoihky/spark-template) `C#/` (class libs → SparkScriptHost). Catalog: `C#/DEMO_CATALOG.md`.

**Lit render API:** [LIT_RENDER_API.md](LIT_RENDER_API.md) — use `world.Rendering().SubmitLit*` (C#: `world.Rendering.SubmitLit*`). **Scene submit parity:** [CSHARP_SCENE_SUBMIT_SYNC.md](CSHARP_SCENE_SUBMIT_SYNC.md). **Factoring:** [SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md](SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md).
