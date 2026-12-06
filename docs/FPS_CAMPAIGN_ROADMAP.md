# FPS campaign roadmap (engine + demo)

Tracks indoor/outdoor first-person gameplay: one `.sparkscene` per map, persistent player, class-based campaign session.

## P0 — indoor/outdoor FPS + transitions (done)

| Item | Status | Type |
|------|--------|------|
| `LevelTransitionDirector` + `LevelTransitionSpec` | Done | `spark/scene/level/` |
| `LevelPortal` | Done | replaces free parse function |
| `FpsPlayerLocomotion` / `FpsPlayerPawn` | Done | classes |
| `FpsCampaignSession` | Done | orchestrator |
| Demo shell | Done | `FpsCampaign3DDemo` → session |

## P1 — look and level quality (done)

| Item | Status | Type |
|------|--------|------|
| `ReflectionProbeComponent` + scene tag | Done | regional IBL / ambient |
| `LevelMapRuntime` mesh collider import | Done | static mesh + rigidbody |
| Regional fog/post (existing) | Done | `ApplyRegionalRenderVolumes` at submit |
| Outdoor / interior `LevelTransitionSpec` | Done | lighting profile + exposure |

## P2 — production (done in demo path)

| Item | Status | Type |
|------|--------|------|
| `SceneInstanceAssetLedger` on unload | Done | `SceneManager::UnloadScene` |
| `FpsCampaignSave` checkpoint (F5) | Done | map, pose, ammo |
| `HitscanWeapon3DComponent` mag + reload (R) | Done | player ECS component |
| `AmmoGrant3DComponent` | Done | map ammo pickups |
| `CheckpointVolume3D` + `LastCheckpoint3D` | Done | F5 spawn hint |
| `ShootingTarget3DComponent` | Done | regen dummies |
| `DamageZone3DComponent` | Done | hazard volumes |
| `Projectile3DComponent` | Done | ballistic / rockets |
| `Usable3DComponent` + `InteractableComponent` (E) | Done | doors / buttons |
| `WeaponPickup3DComponent` + `WeaponLoadout3DComponent` (Q) | Done | swaps |
| `EnemySpawnPoint3DComponent` | Done | prefab waves |
| `ObjectiveMarkerComponent` | Done | mission HUD hooks |
| `DamageZone2DComponent` snapshot | Done | `damage_zone_2d` tag |
| `FpsEncounterDirector` + `PerceptionSensor` in maps | Done | encounter HUD line |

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

Maps: `assets/scenes/fps_outdoor.sparkscene`, `assets/scenes/fps_indoor_bunker.sparkscene`.