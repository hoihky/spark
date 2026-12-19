# Afire module layout (top-level `include/afire`)

| Former path | Current path | Notes |
|-------------|--------------|--------|
| `afire/character/` | `afire/animation/character/` | Motors, root motion arbitration, simulation pipeline |
| `afire/memory/` | `afire/core/` | `SharedPtr`, `UniquePtr`, `AfireMemory.hpp` |
| `afire/gameflow/` | `afire/gameplay/gameflow/` | `GameFlowCoordinator`, persistent run data |
| `afire/imgui/` | `afire/ui/imgui/` | Dear ImGui layer + Vulkan backend glue |
| `afire/text/` | `afire/ui/text/` | `Font` (mesh/UI text) |
| `afire/save/` | `afire/gameplay/save/` | `GameSave` JSON helpers |

## Scene submit & spatial (2025–2026 factoring)

| Area | Path | Notes |
|------|------|--------|
| Lit submit pipeline | `afire/scene/submit/` | `LitSceneSubmitter`, `SceneDrawListSorter`, thin `SceneSubmit.cpp` |
| Frustum cull glue | `afire/scene/submit/SceneSpatialCull.*` | Uses indexes under `afire/scene/spatial/` |
| Acceleration structures | `afire/scene/spatial/` | `BvhTree`, `OctTree`, `QuadTree` — shared by cull, not script API |

Full change log: [SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md](SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md).

Animation clip/skeleton/IK code remains under `afire/animation/` (`locomotion/`, `combat/`, `ik/`, …).