# FPS campaign — maps, components, and demo

**SparkDemo #32 / U — FPS campaign P0** wires multi-map indoor/outdoor FPS: authored `.sparkscene` levels, portals, hitscan weapons, pickups, checkpoints, and encounter hooks. Implementation lives under `src/spark/gameplay/fps/` and `src/spark/demo/FpsCampaign3DDemo.cpp`.

**Roadmap / status:** [`FPS_CAMPAIGN_ROADMAP.md`](../../FPS_CAMPAIGN_ROADMAP.md) (repo `docs/`).

**Compared to ch. 01–06:** Those chapters teach a **code-first** fly-camera arena with analytic ray–sphere tests. The campaign demo uses **`HitscanWeapon3DComponent`** (scene raycast + `Combat3DTarget`) and **serialized level components** — closer to a shipping content pipeline.

## Run the demo

From a release build at the repo root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/SparkDemo
```

In the shell: **U** or demo **#32**. In-map: **F1** cursor capture, **R** reload, **Q** cycle weapons, **F5** quick-save checkpoint, **E** use (doors / interactables).

Reference maps (assets, not absolute paths):

- `assets/scenes/fps_outdoor.sparkscene`
- `assets/scenes/fps_indoor_bunker.sparkscene`

## Architecture (classes)

```
FpsCampaign3DDemo
  └── FpsCampaignSession
        ├── SceneManager + LevelTransitionDirector
        ├── LevelMapRuntime (mesh colliders, gameplay bind per instance)
        ├── FpsPlayerPawn → FpsPlayerLocomotion
        ├── HitscanWeapon3DComponent + WeaponLoadout3DComponent
        ├── FpsEncounterDirector
        └── FpsCampaignSave
```

`LevelMapRuntime::FinalizeLoadedMap(..., SceneManager*)` rebuilds static colliders and binds **`EnemySpawnPoint3DComponent`** / **`Projectile3DComponent`** queries for that scene instance.

## Typical entity stacks

| Role | Components |
|------|-------------|
| Player pawn | `Transform`, `CharacterController3D` or fly rig, `HitscanWeapon3DComponent`, `WeaponLoadout3DComponent`, `LastCheckpoint3DComponent` |
| Level portal | `LevelPortalComponent` + `TriggerVolume3DComponent` (legacy `Portal|…` object names still resolve) |
| Level mood | `LevelPresentationComponent` (lighting profile, IBL, exposure) |
| Door / button | `InteractableComponent` + `Usable3DComponent` + `TriggerVolume3DComponent` |
| Ammo crate | `TriggerVolume3DComponent` + `AmmoGrant3DComponent` |
| Weapon pickup | `TriggerVolume3DComponent` + `WeaponPickup3DComponent` (+ optional template `HitscanWeapon3DComponent` on same entity) |
| Checkpoint | `CheckpointVolume3DComponent` + trigger |
| Training dummy | `Health`, `Damageable`, `Hurtbox3D`, `ShootingTarget3DComponent` |
| Hazard | `DamageZone3DComponent` + trigger |
| Encounter | `EncounterMarkerComponent` + optional `PerceptionSensorComponent` |
| Objective (data) | `ObjectiveMarkerComponent` (HUD wiring optional) |

## Scene snapshot tags (`.sparkscene` `C` lines)

Handlers live in `ComponentSnapshotHandlersGameplay.cpp`. Payloads are space-separated unless noted.

| Tag | Component | Notes |
|-----|-----------|--------|
| `level_portal` | `LevelPortalComponent` | `"path" "spawn" radius enabled [requireInteract]` — interact-only doors set last field to `1` |
| `level_presentation` | `LevelPresentationComponent` | Lighting profile enum, IBL, exposure scale |
| `encounter_marker` | `EncounterMarkerComponent` | Encounter id string |
| `hitscan_weapon_3d` | `HitscanWeapon3DComponent` | Damage, range, cooldown, reload, mag sizes, optional saved ammo |
| `ammo_grant_3d` | `AmmoGrant3DComponent` | `mag reserve destroyOwner enabled [grantOnce]` — **`grantOnce` defaults true** |
| `weapon_pickup_3d` | `WeaponPickup3DComponent` | `"weaponId" useTemplate destroyOwner [pickupOnce]` — **`pickupOnce` defaults true** |
| `weapon_loadout_3d` | `WeaponLoadout3DComponent` | Slot table for **Q** swap |
| `usable_3d` | `Usable3DComponent` | GLFW key code (default 69 = E), enabled |
| `checkpoint_volume_3d` | `CheckpointVolume3DComponent` | Filter tag, map path, enabled |
| `last_checkpoint_3d` | `LastCheckpoint3DComponent` | `"name" "mapPath"` on player |
| `shooting_target_3d` | `ShootingTarget3DComponent` | Regen delay |
| `damage_zone_3d` | `DamageZone3DComponent` | DPS + filter |
| `projectile_3d` | `Projectile3DComponent` | Bind queries at map finalize; lifetime hits call deferred destroy |
| `enemy_spawn_point_3d` | `EnemySpawnPoint3DComponent` | Prefab path, waves, tag filter |
| `objective_marker` | `ObjectiveMarkerComponent` | Id + description (HUD optional) |

Shared combat/draw kinds (`hurtbox_3d`, `combat_hurt_flash_3d`, `physics_layer_3d`, `trigger_volume_3d`, `interactable`, …) are documented in the [3D components handbook](10-3d-components-handbook.md) and [game component reference](../1-overview-architecture/07-game-component-reference.md).

## Code patterns

### Hitscan on the player

```cpp
#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"

HitscanWeapon3DComponent* weapon = pawn->GetComponent<HitscanWeapon3DComponent>();
weapon->TickReloadInput(input, deltaSeconds);
if (pawn != nullptr && input.IsMouseButtonPressedThisFrame(0)) {
    Utf8String label;
    weapon->TryFire(world, pawn, eyePos, forward, label, &impactWorld);
}
```

`TryFire` uses `ScenePhysicsRaycast3D` + `Combat3DTarget::ApplyDamage`. Set `BindScene` / `BindQueries` on the weapon when not driven by `FpsCampaignSession`.

### Press **E** on a door

Preferred API: **`world.Gameplay().InteractPress(*player)`** (FPS session does this on **E**). Pair **`InteractableComponent`** + optional **`Usable3DComponent`** (overlap tracking for prompts) + **`TriggerVolume3DComponent`**.

For doors that must not walk-through auto-load, set **`LevelPortalComponent::SetRequireInteract(true)`**. After map finalize, session binds `SetOnInteract` → `LevelTransitionDirector::Request`.

`InteractableComponent::IsInstigatorInRange` uses a sibling **`TriggerVolume3DComponent`** when present, else 3D radius from the owner transform.

### One-shot pickups

`AmmoGrant3DComponent` and `WeaponPickup3DComponent` default to **grant once / pickup once**. Set `SetGrantOnce(false)` or `SetPickupOnce(false)` for repeatable crates. Scene lines omitting the fifth field keep the default **once**.

### Portals

Resolve authored portals with `LevelPortal::TryResolve(object)` (component first). Session code calls `LevelTransitionDirector` for fade + load; player persists across maps.

## Tick order note

`FpsCampaignSession` runs **`SimulateAll3D`** (triggers) in its tick; component `OnUpdate` hooks (including `Usable3DComponent`) run from `GameWorld::UpdateGameObjects` in the engine slice. Author interaction after physics when polling triggers manually.

## Known gaps (demo path)

| Item | Status |
|------|--------|
| C# / Python bindings for FPS kinds | C++ + `.sparkscene` is the reference path |
| Repeatable ammo without `grantOnce=false` | Intentionally one-shot by default |

Entering the bunker (door **E** or walk-in portal) completes objective id `reach_bunker`. Nearby interactables surface as `[E] <prompt>` on the help control line.

## Related chapters

- [04 — Shooting](04-shooting.md) (tutorial hitscan vs ECS weapon)
- [08 — Physics 3D product path](08-physics-3d-product-path.md)
- [10 — 3D components handbook](10-3d-components-handbook.md)
- [Scenes and saves](../1-overview-architecture/11-scenes-and-saves.md)
- [Triggers (3D)](../5-physics/09-triggers-contacts-and-showcase.md)

Next: [3D systems map](00-3d-game-systems-map.md).