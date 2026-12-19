# AfireForge — Roadmap

Plan for evolving **AfireForge** (ForgeLang → glTF) from a shippable v1.1 loop into production AI/agent modeling and editor-integrated authoring.

**Related:** [`docs/forge/forge-lang.md`](forge/forge-lang.md), [`docs/forge/ai-system-prompt.md`](forge/ai-system-prompt.md), [`programming-guide/1-overview-architecture/15-afireforge.md`](programming-guide/1-overview-architecture/15-afireforge.md), demo **#33** `ForgeShowcase3DDemo`, [`OPEN_WORLD_ACTION_ROADMAP.md`](OPEN_WORLD_ACTION_ROADMAP.md) E5b.

---

## 1. Done (v1.1)

| Piece | Role |
|-------|------|
| ForgeLang parse / eval | Deterministic Tier A solids + Tier B skin/clip |
| Manifold CSG | `carve` / `keep` via native Manifold solids (not SDF surface-nets) |
| `fuse` / `join` | Vertex concat (characters / skinning) |
| `coat` | PBR factors |
| `paint` + `uv_*` | Allowlisted albedo; UV box/cyl/sphere; embed in `.glb` |
| `GltfBinaryWriter` | Rigid + skinned glTF 2.0 with materials / joints / clips |
| `ForgeModelingSubsystem` | Sync + async `Pump`; spawn via `GltfAssetBinder` |
| `IForgePromptProvider` | **Passthrough** shipped; HttpCloud offline template; LocalLlm stub |
| Tests | `tests/forge/ForgeLangTest.cpp` |
| Showcase | AfireDemo **#33** — humanoid Idle + painted Manifold flange |

---

## 2. Next backlog

| ID | Feature | Priority | Notes |
|----|---------|----------|--------|
| F-N1 | **HTTPS `HttpCloudForgeProvider`** | P1 | Real chat-completions transport (endpoint / apiKey / model) |
| F-N2 | **Editor Forge panel** | P1 | Script in → live glb out → spawn (`afire/editor/`) |
| F-N3 | **Clip library** | P1 | Reusable Idle / Walk / Wave templates beyond inline `clip(...)` |
| F-N4 | **Multi-material `.glb`** | P1 | Multiple primitives / coats (writer is single-material today) |
| F-N5 | **Local LLM provider** | P2 | Runtime behind `AFIRE_ENABLE_FORGE_LOCAL_LLM` |
| F-N6 | **Extra texture paints** | P2 | ORM / normal maps beyond albedo `paint()` |

**Explicitly deferred from C# milestone:** Forge interop (`afire_forge*`) — C++ / docs only until a later bindings pass.

---

## 3. References

- Open-world tracking: E5b in [`OPEN_WORLD_ACTION_ROADMAP.md`](OPEN_WORLD_ACTION_ROADMAP.md)
- Gaps row: [`SCENE_AND_RENDERING_GAPS.md`](SCENE_AND_RENDERING_GAPS.md) §2.5 Procedural / AI modeling

---

*Last updated: after Manifold CSG + `paint()` (v1.1).*
