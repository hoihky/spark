# ForgeLang

Afire-owned procedural modeling language for **AfireForge**. AI agents and tools emit ForgeLang; the engine evaluates scripts deterministically and writes glTF 2.0 `.glb` files loadable via `WorldAssets::TryLoadGltf` / `TryLoadSkinnedGltf`.

**Implementation status:** **v1.1** shipped (Manifold CSG + `paint()`). Roadmap / Next backlog: [`FORGE_ROADMAP.md`](../FORGE_ROADMAP.md).

Units: **meters**. Space: **Y-up, right-handed** (glTF / Afire).

## Grammar (EBNF)

```ebnf
program     = { stmt } ;
stmt        = binding | directive ;
binding     = IDENT "=" expr ;
expr        = primary { "|" pipe } ;
pipe        = IDENT [ "(" [ args ] ")" ] ;
primary     = IDENT | call | literal | list | dict ;
call        = IDENT "(" [ args ] ")" ;
args        = arg { "," arg } ;
arg         = [ IDENT "=" ] expr ;
literal     = number | string | bool | tuple ;
tuple       = "(" expr "," expr [ "," expr ] ")" ;
list        = "[" [ expr { "," expr } ] "]" ;
dict        = "{" [ IDENT ":" expr { "," IDENT ":" expr } ] "}" ;
directive   = call ;   (* export / export_skinned / loop_clip at statement level *)
```

Comments: `#` to end of line. Identifiers: `[A-Za-z_][A-Za-z0-9_]*`.

## Tier A — solids and materials

| Verb | Meaning |
|------|---------|
| `box(sx,sy,sz)` | Axis-aligned box, size along XYZ, centered at origin |
| `cyl(r,h)` | Cylinder along Y, radius `r`, height `h` |
| `sphere(r)` | Sphere radius `r` |
| `capsule(r,h)` | Capsule along Y (cylinder + hemispheres) |
| `cone(r,h)` | Cone along Y |
| `prism(n,r,h)` | Regular n-gon prism |
| `move(x,y,z)` / `move((x,y,z))` | Translate |
| `turn(axis, deg)` | Rotate; `axis` is `X`/`Y`/`Z` or `(x,y,z)` |
| `size(sx,sy,sz)` | Non-uniform scale |
| `fuse(other)` / `join(other)` | Merge triangle meshes (preferred for characters; concat, not boolean) |
| `carve(other)` / `carve(other, at=[...])` | CSG difference via **Manifold** mesh booleans |
| `keep(other)` | CSG intersection via **Manifold** mesh booleans |
| `uv_box()` / `uv_cyl()` / `uv_sphere()` | Project UVs (box / cylindrical / spherical) |
| `coat(name, color=(r,g,b), metal=m, rough=r, emis=(r,g,b))` | PBR coat factors (tint multiplies paint albedo) |
| `paint(path)` | Albedo from allowlisted asset path (`textures/…` png/jpg/jpeg/tga under asset roots); embedded in `.glb` |
| `export(node, "cache/key")` | Emit rigid glb |

### Example

```text
plate = box(4, 2, 0.4)
  | uv_box()
  | coat("steel", color=(0.55, 0.68, 0.85), metal=0.9, rough=0.25)
  | paint("textures/forest_texture.png")
  | carve(cyl(0.5, 1))
  | carve(cyl(0.25, 1), at=[(-1.4,-0.5,0), (-1.4,0.5,0), (1.4,-0.5,0), (1.4,0.5,0)])
export(plate, "props/flange")
```

## Tier B — skinning and animation

| Verb | Meaning |
|------|---------|
| `bone(name, parent, length)` | Joint; `parent` is `""` or name |
| `armature(bones=[...])` | Explicit armature |
| `humanoid()` | Built-in biped template (≤128 joints) |
| `bind(mesh, armature, method="distance", radius=r)` | Auto skin weights |
| `rigid_skin(mesh, boneName)` | Full weight on one bone |
| `pose(armature, {Bone: (ex,ey,ez)})` | Euler degrees pose |
| `clip(name, fps, {frame: pose...})` | Animation clip |
| `loop_clip(name)` | Mark clip looping (extras) |
| `export_skinned(mesh, armature, clips=[...], "key")` | Emit skinned glb |

### Example

```text
body = capsule(0.25, 1.2) | coat("skin", color=(0.9, 0.75, 0.65), rough=0.6)
arm = humanoid()
skinned = bind(body, arm, method="distance", radius=0.45)
idle = clip("Idle", 30, {
  0: pose(arm, {}),
  15: pose(arm, {Spine: (0, 8, 0)}),
  30: pose(arm, {})
})
export_skinned(skinned, arm, clips=[idle], "chars/capsule_humanoid")
```

## Errors

Diagnostics are `{ line, column, code, message }` so agents can repair scripts. Common codes: `E_LEX`, `E_PARSE`, `E_UNKNOWN_VERB`, `E_TYPE`, `E_JOINT_LIMIT`, `E_EXPORT`.

## Security

ForgeLang has **no filesystem write** verbs. `paint(path)` resolves only under `AFIRE_ASSETS_DIR` / `AFIRE_BUILD_ASSETS_DIR` (image extensions png/jpg/jpeg/tga; `..` rejected). The albedo is **embedded** in the exported `.glb` as `baseColorTexture`.
