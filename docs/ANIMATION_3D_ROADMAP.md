# 3D Animation — Engine Roadmap & Tracked Tasks

Living plan for **skeletal mesh playback**, **gameplay-driven clip control**, **blending**, **events**, and **scale**. It complements the high-level traversal/combat items in [`OPEN_WORLD_ACTION_ROADMAP.md`](OPEN_WORLD_ACTION_ROADMAP.md) (Phase F) with concrete engine work items, and the cross-system gap summary in [`3D_ACTION_GAME_GAPS.md`](3D_ACTION_GAME_GAPS.md).

**Architecture anchors:** [`ARCHITECTURE_AND_DEVELOPER_GUIDE.md`](ARCHITECTURE_AND_DEVELOPER_GUIDE.md) §5.8, [`ANIMATION_SAMPLE_ASSETS.md`](ANIMATION_SAMPLE_ASSETS.md), `include/spark/animation/Skeleton.hpp`, `include/spark/ecs/components/animation/AnimatorComponent.hpp`, `include/spark/ecs/components/animation/Character3DAnimFsmComponent.hpp`, `src/spark/scene/skinned_mesh_gltf.cpp`, `src/spark/scene/submit/` (`LitSceneSubmitter`, `SceneMeshSubmitCollectors`), `shaders/scene.vert`.

**2D reference (target parity for gameplay drivers):** `SpriteAnimatorComponent`, `Sprite2DCharacterAnimFsmComponent` — see [`2D_ARPG_FEATURES.md`](2D_ARPG_FEATURES.md).

---

## How to track work

| Convention | Meaning |
|------------|---------|
| **Task ID** | `AN3D-M{milestone}-{nn}` — stable across PRs and issues |
| **Priority** | **P0** must for milestone exit · **P1** should · **P2** nice |
| **Status** | Use GitHub issue state, or check boxes in this file when merging |

**Suggested GitHub labels:** `animation`, `3d`, `milestone-M1` … `milestone-M6`

**Issue title format:** `[AN3D-M1-03] Animator: loop modes (Loop / Once / Hold)`

Copy the **Issue body** block under each task when filing issues (or use the bulk script in [§8](#8-bulk-github-issue-creation-optional)).

---

## Current baseline (as of this doc)

| Area | Status |
|------|--------|
| glTF skinned load (first skinned node) | Done — `TryLoadSkinnedCharacterFromGltf`, `WorldAssets::LoadSkinnedGltf` |
| Joint palette GPU skinning (≤64 joints) | Done — SSBO + `scene.vert` / shadow pass |
| Single-clip playback | Done — `AnimatorComponent` (loop modes, crossfade, `ComputeJointPalette`) |
| Lit + shadow skinned draws | Done — `SceneSubmit`, `VulkanRenderer` |
| Walk clip heuristic | Done — name contains `"walk"` |
| Bind-up / facing yaw helpers | Done — `SkinnedGltfAsset` |
| Loop modes / crossfade / clip API (M1) | Done — `AnimLoopMode`, `SetClipIndexWithCrossfade`, C/C# bindings |
| 3D animation state machine (M2) | Done — `Character3DAnimFsmComponent` (locomotion, blend, combat, AI blackboard) |
| Clip blending / crossfade | **1D speed blend tree + crossfade-from-blend precedence** (M3 done) |
| Animation events / root motion | **M4 complete** (events, root motion, attachments, C#) |
| Foot IK + aim IK | **M5-09, M5-10** done — `FootIkComponent`, `AimIkComponent`, `SkinnedIkService` |
| C# / C API clip control | Done (M1) — loop mode, finished, crossfade, clip names |

---

## Milestone overview

| Milestone | Goal | Depends on | Maps to open-world |
|-----------|------|------------|-------------------|
| **M1** | Animator v1 — API, loop modes, crossfade, cull | — | F3 prerequisite |
| **M2** | 3D character FSM — locomotion + combat overlays | M1 | F3, F4 |
| **M3** | Blend tree lite — 2-clip + 1D speed tree | M1 | F3 |
| **M4** | Gameplay hooks — events, root motion, attachments | M1, M2 | F4, G1 |
| **M5** | Scale & content — joints, materials, morph, IK | M1–M3 | F5, A2 budgets |
| **M6** | Tooling & pipeline — export rules, debug viz | M1 | §0 content pipeline |
| **M7** | General gameplay animation — 2D blend, graphs, LOD | M3, M4 | OPEN_WORLD F8–F10; team-scale / analog locomotion |

**Recommended order:** M1 → M2 → M3 → M4 (M5/M6/M7 in parallel where possible).

---

## M1 — Animator v1 (API + playback semantics)

**Exit criteria:** A C# or gameplay module can switch clips, play one-shots, and query clip finished **without** custom engine C++. `SceneSubmit` skips off-screen skinned draws when spatial policy is enabled.

| ID | Task | P | Status |
|----|------|---|--------|
| AN3D-M1-01 | **C++ API:** `AnimatorComponent` — `GetClipCount`, `GetClipName`, `FindClipIndexByName`, document thread/ownership | P0 | [x] |
| AN3D-M1-02 | **Loop mode:** `enum class AnimLoopMode { Loop, Once, Hold }` on animator; `Skeleton::ComputePalette` respects mode (no `fmod` for Once/Hold) | P0 | [x] |
| AN3D-M1-03 | **`IsClipFinished()`** for `Once` (mirror `SpriteAnimatorComponent`) | P0 | [x] |
| AN3D-M1-04 | **Clip change:** `SetClipIndex` resets time (configurable); optional `SetClipIndexWithCrossfade(index, durationSec)` | P0 | [x] |
| AN3D-M1-05 | **Crossfade v1:** two-clip palette lerp (fixed duration, e.g. 0.15–0.25 s) — lerp TRS per joint then solve hierarchy | P0 | [x] |
| AN3D-M1-06 | **C API:** `spark_animator_set_clip`, `get/set_time`, `get/set_speed`, `get_loop_mode`, `is_finished`, clip count/name | P0 | [x] |
| AN3D-M1-07 | **C# bindings:** expose M1 API on `AnimatorComponent` (not only `Create`) | P0 | [x] |
| AN3D-M1-08 | **`SceneSubmit`:** skinned collection via `ForEachSkinnedDrawableInViewFrustum` when `Scene` has spatial partition (match rigid cull path) | P1 | [x] |
| AN3D-M1-09 | **Tests / demo:** Character or ThreeDDemo — switch idle/walk/run by key; one-shot clip with finished callback | P1 | [x] |
| AN3D-M1-10 | **Docs:** update ARCHITECTURE §5.8 + bindings README with animator usage | P1 | [x] |

<details>
<summary>Issue template — AN3D-M1-02 (example)</summary>

**Title:** `[AN3D-M1-02] Animator: loop modes (Loop / Once / Hold)`

**Body:**
```
Milestone: M1 — Animator v1
Priority: P0

## Summary
Add loop mode to AnimatorComponent and stop unconditional fmod looping in Skeleton::ComputePalette for Once/Hold.

## Acceptance
- [ ] Once: clip stops at duration; IsClipFinished true
- [ ] Hold: clip stops at last frame
- [ ] Loop: current behavior preserved
- [ ] C# + C API exposed

## Files (expected)
- include/spark/ecs/components/animation/AnimatorComponent.hpp
- src/spark/animation/Skeleton.cpp
- bindings (C API + C#)
```
</details>

---

## M2 — 3D character animation FSM

**Exit criteria:** Maze3D / CharacterCamera demo use a reusable component; no hard-coded `walkClipIndex` in game code. Locomotion + optional combat overlay behave like 2D FSM.

| ID | Task | P | Status |
|----|------|---|--------|
| AN3D-M2-01 | **New component:** `Character3DAnimFsmComponent` — drives `AnimatorComponent` on same object | P0 | [x] |
| AN3D-M2-02 | **Locomotion input:** speed from `Rigidbody3DComponent` / `CharacterController3D` (parent chain) or gameplay APIs | P0 | [x] |
| AN3D-M2-03 | **Clip resolution:** by explicit indices or name patterns (`idle`, `walk`, `run`, `sprint`) | P0 | [x] |
| AN3D-M2-04 | **Combat overlay:** optional attack/hurt/stagger/death clips (non-loop); priority over locomotion | P1 | [x] |
| AN3D-M2-05 | **Blackboard hook:** `kAiBlackboardIntCharacter3DCombatCommand` slot on `AiAgentComponent` | P1 | [x] |
| AN3D-M2-06 | **`RequestAttack` / `RequestHurt` / `RequestStagger` / `RequestDeath`** public API | P1 | [x] |
| AN3D-M2-07 | **Component order:** `UpdatePriority` + `GameObject` stable-sort documented | P1 | [x] |
| AN3D-M2-08 | **Refactor demos:** `Maze3DDemo`, `CharacterCameraDemo`, `ThreeDDemo` use FSM + skeleton clip resolve | P0 | [x] |
| AN3D-M2-09 | **C# + C API:** `spark_char_3d_fsm_*`, `AddCharacter3DAnimFsm()` | P1 | [x] |
| AN3D-M2-10 | **Docs:** programming guide skinned-characters + component reference | P1 | [x] |

---

## M3 — Blend tree lite

**Exit criteria:** Walk→run transition is smooth via blend parameter (e.g. normalized speed). No visible pop when crossing threshold.

| ID | Task | P | Status |
|----|------|---|--------|
| AN3D-M3-01 | **`Skeleton::ComputeBlendedPalette(clipA, clipB, t)`** — blend local TRS per joint, then hierarchy + bind | P0 | [x] |
| AN3D-M3-02 | **Animator blend state:** `SetBlend(clips, weight)` or dual-clip + `blend01` updated each frame | P0 | [x] |
| AN3D-M3-03 | **1D blend tree data:** ordered `{threshold, clipIndex}` pairs; evaluator returns clip pair + local t | P0 | [x] |
| AN3D-M3-04 | **FSM integration:** `CharacterAnim3DComponent` feeds speed01 into blend tree instead of discrete switches | P0 | [x] |
| AN3D-M3-05 | **Crossfade interaction:** blend tree output composes with M1 crossfade (define precedence) | P1 | [x] |
| AN3D-M3-06 | **Debug:** log/display active clips + blend weight (dev overlay or HUD line) | P2 | [x] |
| AN3D-M3-07 | **Demo:** CharacterCamera — analog walk/run from stick magnitude | P1 | [x] |
| AN3D-M3-08 | **Unit tests:** blend at t=0, 1, 0.5 matches single-clip palettes | P2 | [x] |

---

## M4 — Gameplay hooks (events, root motion, attachments)

**Exit criteria:** One melee attack can spawn hitbox from an animation event; optional root motion moves character with “in place” toggle.

| ID | Task | P | Status |
|----|------|---|--------|
| AN3D-M4-01 | **Event schema:** clip name + time + event name (+ optional float/int payload) — JSON sidecar or glTF extras | P0 | [x] |
| AN3D-M4-02 | **Runtime:** fire `SignalId::AnimationEvent` (or dedicated callback) when playback crosses event time (once per crossing) | P0 | [x] |
| AN3D-M4-03 | **Editor/export note:** document Blender → glTF event naming convention | P1 | [x] |
| AN3D-M4-04 | **Root motion extraction:** per-frame delta from chosen root/hips joint in clip space | P1 | [x] |
| AN3D-M4-05 | **`RootMotionComponent`:** apply delta to owner transform or motor; `inPlace` flag disables translation | P1 | [x] |
| AN3D-M4-06 | **Attachment component:** bind child `GameObject` to joint index/name; update local/world each frame | P1 | [x] |
| AN3D-M4-07 | **Hit windows:** sample doc + demo sphere/capsule enabled between event `active_start` / `active_end` | P1 | [x] |
| AN3D-M4-08 | **Combat demo slice:** minimal attack clip + event-driven hit trace (ties to OPEN_WORLD G1) | P2 | [x] |
| AN3D-M4-09 | **C# events:** subscribe from gameplay module | P1 | [x] |

---

## M5 — Scale & content breadth

**Exit criteria:** Documented path for 100+ skinned NPCs within frame budget OR art rules for ≤64 joints + shared clips; glTF validation catches common failures at load.

| ID | Task | P | Status |
|----|------|---|--------|
| AN3D-M5-01 | **Joint limit strategy:** raise `MaxJoints` to 128 *or* split palette across two SSBO binds (design doc + pick one) | P1 | [ ] |
| AN3D-M5-02 | **Palette cache:** keyed by `(skeleton*, clip, quantizedTime)` for identical instances | P1 | [x] |
| AN3D-M5-03 | **Budget enforcement:** max skinned draws / palette updates per frame (OPEN_WORLD A2) | P1 | [x] |
| AN3D-M5-04 | **glTF interpolation:** STEP path type for stepped keys | P2 | [ ] |
| AN3D-M5-05 | **glTF interpolation:** CUBICSPLINE (or document unsupported + exporter preset) | P2 | [ ] |
| AN3D-M5-06 | **Multi-primitive skinned mesh:** all skinned primitives merged; per-primitive submeshes + `MultiMaterialComponent` | P1 | [x] |
| AN3D-M5-07 | **Skinned glTF PBR:** normal + ORM textures from materials (align with `MaterialComponent`) | P1 | [x] |
| AN3D-M5-08 | **Morph targets:** load + CPU blend 1–4 shapes (or GPU attribute stream) | P2 | [ ] |
| AN3D-M5-09 | **Foot IK (v1):** raycast down; adjust ankle/knee with simple two-bone IK | P2 | [x] |
| AN3D-M5-10 | **Aim / look-at IK (v1):** spine chain partial blend toward target | P2 | [x] |
| AN3D-M5-11 | **Retargeting:** *spike only* — document defer; optional later milestone | P2 | [ ] |

---

## M7 — General gameplay animation (graphs, 2D blend, scale)

**Exit criteria:** Game code drives locomotion with **two blend parameters** (e.g. speed + direction) and **data-defined action states** without new engine FSM subclasses; many agents respect animation LOD budget.

| ID | Task | P | Status |
|----|------|---|--------|
| AN3D-M7-01 | **2D blend evaluator** — two parameters → clip weights (Cartesian or polar) on `Skeleton` / `Animator` | P0 | [ ] |
| AN3D-M7-02 | **`AnimationGraphComponent`** — serializable states, transitions, conditions (game fills clip names) | P0 | [ ] |
| AN3D-M7-03 | **Layer stack snapshot handlers** — masks + stack persist in `spark_scene_v4` | P1 | [ ] |
| AN3D-M7-04 | **Joint lookup by name** — stable across glTF assets on `Skeleton` | P1 | [ ] |
| AN3D-M7-05 | **Root motion arbitration API** — motor vs clip ownership flags documented + enforced in `Character3DBody` path | P1 | [ ] |
| AN3D-M7-06 | **Reach IK extension** — two-hand / carry target hooks on IK service | P2 | [ ] |
| AN3D-M7-07 | **Animation LOD** — reduce palette update rate by distance / budget tier (`MeshLodLevel::paletteUpdateStride` → `SkinnedPaletteResolver` off-stride cache/bind pose) | P1 | [~] |
| AN3D-M7-08 | **2D sprite velocity blend** — `SpriteAnimator` mix by `velocity` vector (top-down / side) | P1 | [ ] |
| AN3D-M7-09 | **Retargeting spike** — feasibility doc or minimal bone-map prototype (extends M5-11) | P2 | [ ] |

---

## M6 — Tooling & content pipeline

**Exit criteria:** Artists have a one-page export checklist; engineers get skeleton debug draw and load-time warnings.

| ID | Task | P | Status |
|----|------|---|--------|
| AN3D-M6-01 | **`docs/BLENDER_GLTF_ANIMATION_EXPORT.md`** — joints ≤64, naming, clip names, no unsupported interpolators | P0 | [x] |
| AN3D-M6-02 | **Load validation:** warnings for joint count, zero duration, missing inverse bind, no animations | P0 | [x] |
| AN3D-M6-03 | **Debug draw:** skeleton lines in world (dev key / demo flag) | P1 | [x] |
| AN3D-M6-04 | **Debug HUD:** clip name, time, loop mode, blend weight | P1 | [x] |
| AN3D-M6-05 | **Sample assets:** document Fox / CesiumMan clip tables and FSM resolve (`ANIMATION_SAMPLE_ASSETS.md`) | P1 | [x] |
| AN3D-M6-06 | **CI smoke:** load skinned glTF headless; assert joint count & one palette sample | P2 | [x] |

---

## Dependency graph

```mermaid
flowchart TB
  M1[M1 Animator v1]
  M2[M2 Character FSM]
  M3[M3 Blend tree]
  M4[M4 Events / root motion]
  M5[M5 Scale / IK / content]
  M6[M6 Tooling]
  M7[M7 Graphs / 2D blend]
  M1 --> M2
  M1 --> M3
  M2 --> M3
  M1 --> M4
  M2 --> M4
  M1 --> M5
  M3 --> M5
  M1 --> M6
  M3 --> M7
  M4 --> M7
```

---

## Mapping to OPEN_WORLD_ACTION_ROADMAP (Phase F)

| Open-world ID | 3D animation milestone |
|---------------|--------------------------|
| F3 Locomotion blend tree | M3 (+ M2 thresholds) |
| F4 Hit reactions, staggers | M2 combat overlay + M4 events |
| F5 IK foot / aim | M5-09, M5-10 |
| F8 2D locomotion blend | M7-01 |
| F9 Data-driven animation graph | M7-02 |
| F10 Root motion arbitration | M7-05 |
| G1 Hit model (animation windows) | M4-07, M4-08 |
| A2 Frame budgets (skinned cap) | M5-03, M7-07 |
| K7 Fixed-step AI + anim | M7-07 (LOD), OPEN_WORLD A4 |

---

## 8. Bulk GitHub issue creation (optional)

From repo root, with [`gh`](https://cli.github.com/) authenticated:

```bash
# Example — one issue; repeat with title/body from tables above
gh issue create \
  --title "[AN3D-M1-01] Animator: clip count, names, FindClipIndexByName" \
  --label "animation,3d,milestone-M1" \
  --body "$(cat <<'EOF'
Milestone: M1 — Animator v1
Priority: P0

## Summary
Expose clip enumeration and lookup on AnimatorComponent / Skeleton.

## Acceptance
- [ ] GetClipCount / GetClipName on AnimatorComponent
- [ ] FindClipIndexByName (case-insensitive optional)
- [ ] C API + C# bindings
EOF
)"
```

Create labels once:

```bash
gh label create "animation" --description "Skeletal / clip animation" --color "1d76db" 2>/dev/null || true
gh label create "3d" --description "3D engine features" --color "5319e7" 2>/dev/null || true
for m in 1 2 3 4 5 6; do
  gh label create "milestone-M${m}" --description "ANIMATION_3D_ROADMAP M${m}" --color "0e8a16" 2>/dev/null || true
done
```

**Task checklist file:** track completion by checking boxes in this document in the same PR that closes each issue.

---

## 9. References in this repo

| Path | Role |
|------|------|
| `include/spark/animation/Skeleton.hpp` | Clips, palette, joint limit |
| `src/spark/scene/skinned_mesh_gltf.cpp` | glTF import |
| `include/spark/ecs/components/animation/AnimatorComponent.hpp` | Runtime playback |
| `include/spark/ecs/components/animation/Sprite2DCharacterAnimFsmComponent.hpp` | 2D FSM pattern to mirror |
| `src/spark/scene/submit/SceneSubmit.cpp` | Thin wrappers to `LitSceneSubmitter` |
| `src/spark/scene/submit/LitSceneSubmitter.cpp` | Skinned + rigid collect inside full-world fill |
| `src/spark/scene/submit/SceneSubmitLighting.cpp` | Directional light / profile overrides during submit |
| `src/spark/scene/submit/SceneSubmitMaterial.cpp` | Material texture resolve into `sceneTextures` |
| `src/spark/scene/submit/SceneDrawListSorter.cpp` | Opaque vs transparent draw partition |
| `shaders/scene.vert` | GPU skinning |
| `src/spark/demo/Maze3DDemo.cpp` | Skinned character integration |
| **spark-sharp** `scripting/bindings/generated/Spark.Bindings/` | C# animator API (`AnimatorComponent`, loop modes, crossfade) |

---

*Last updated: 3D animation roadmap — milestones M1–M7. Revise task status via PR checkbox edits or linked GitHub issues.*
