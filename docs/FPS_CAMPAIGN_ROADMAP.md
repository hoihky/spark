# FPS campaign roadmap (engine + demo)

Tracks indoor/outdoor first-person gameplay: one `.afirescene` per map, persistent player, class-based campaign session.

**Programming guide:** [FPS campaign components](programming-guide/9-3d-game/11-fps-campaign-components.md) · **Demo:** AfireDemo **#32 / U**.

## P0 — indoor/outdoor FPS + transitions (done)

| Item | Status | Type |
|------|--------|------|
| `LevelTransitionDirector` + `LevelTransitionSpec` | Done | `afire/scene/level/` |
| `LevelPortalComponent` / `LevelPortal` | Done | component + resolver (legacy portal names) |
| `FpsPlayerLocomotion` / `FpsPlayerPawn` | Done | classes |
| `FpsCampaignSession` | Done | orchestrator |
| Demo shell | Done | `FpsCampaign3DDemo` → session |

## P1 — look and level quality (done)

| Item | Status | Type |
|------|--------|------|
| `ReflectionProbeComponent` + scene tag | Done | regional IBL / ambient |
| `LevelMapRuntime` mesh collider import | Done | static mesh + rigidbody |
| Regional fog/post (existing) | Done | `ApplyRegionalRenderVolumes` at submit |
| Outdoor / interior `LevelTransitionSpec` | Done | lighting profile + exposure via `LevelPresentationComponent` |

## P2 — production (done in demo path)

| Item | Status | Type |
|------|--------|------|
| `SceneInstanceAssetLedger` on unload | Done | `SceneManager::UnloadScene` |
| `FpsCampaignSave` checkpoint (F5) | Done | map, pose, ammo |
| `HitscanWeapon3DComponent` mag + reload (R) | Done | player ECS component (replaces ad-hoc hitscan helper) |
| `AmmoGrant3DComponent` | Done | map ammo pickups; **`grantOnce` default true** |
| `CheckpointVolume3D` + `LastCheckpoint3D` | Done | F5 spawn hint |
| `ShootingTarget3DComponent` | Done | regen dummies |
| `DamageZone3DComponent` | Done | hazard volumes |
| `Projectile3DComponent` | Done | lifetime / hit → deferred destroy |
| `Usable3DComponent` + `InteractableComponent` (E) | Done | syncs trigger overlaps each frame |
| `WeaponPickup3DComponent` + `WeaponLoadout3DComponent` (Q) | Done | **`pickupOnce` default true** |
| `EnemySpawnPoint3DComponent` | Done | prefab waves |
| `ObjectiveMarkerComponent` | Done | mission data; HUD hook optional |
| `DamageZone2DComponent` snapshot | Done | `damage_zone_2d` tag |
| `FpsEncounterDirector` + `PerceptionSensor` in maps | Done | encounter HUD line |

## P3 — polish

| Item | Status | Notes |
|------|--------|--------|
| Objective markers on help HUD | Done | Active `ObjectiveMarkerComponent` lines in help detail |
| Complete `reach_bunker` on bunker transition | Done | Persisted in session; reapplied on map reload |
| Interact prompt UX | Done | `[E] <prompt>` prepended to control hints when in range |
| Door → portal via interact | Done | `LevelPortalComponent::requireInteract` + `world.Gameplay().InteractPress` (E) |
| Walk-in portals | Done | Auto transition when `requireInteract` is false |
| Snapshot / scene load tests | Done | `FpsCampaignSceneComponentsTest`, `FpsGameplaySnapshotRoundTripTest` |
| CI gameplay filter | Done | `.github/workflows/gameplay-tests.yml` (`Fps*` / portal / snapshot) |
| Editor FPS inspector | Done | Level portal + hitscan weapon widgets |
| C# / Python bindings for new kinds | Partial | C++ + `.afirescene` path is reference |

## Architecture (object-oriented)

```
FpsCampaign3DDemo
  └── FpsCampaignSession
        ├── SceneManager + LevelTransitionDirector
        ├── LevelMapRuntime (physics/colliders per instance)
        ├── FpsPlayerPawn → FpsPlayerLocomotion
        ├── HitscanWeapon3DComponent (on FpsPlayerPawn)
        ├── FpsEncounterDirector
        └── FpsCampaignSave
```

Maps: `assets/scenes/fps_outdoor.afirescene`, `assets/scenes/fps_indoor_bunker.afirescene`.