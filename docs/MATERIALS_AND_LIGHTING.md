# Materials & lighting — capabilities and gaps

This note complements [`LIGHTING_AND_SHADOWS.md`](LIGHTING_AND_SHADOWS.md) (shadows + punctual caps) and the feature catalog in [`ARCHITECTURE_AND_DEVELOPER_GUIDE.md`](ARCHITECTURE_AND_DEVELOPER_GUIDE.md). For action-game material gaps (glTF import, texture budget, serialization), see [`3D_ACTION_GAME_GAPS.md`](3D_ACTION_GAME_GAPS.md) §2. It answers: **what composition Spark can express today**, **what lights exist**, and **what is still missing** if you want parity with larger engines or glTF feature sets.

---

## Material composition (today)

| Channel | CPU / ECS | GPU / shader | Notes |
|--------|-----------|----------------|-------|
| **Base color** | `MaterialComponent` tint + optional `SetBaseColorTexture` | `SceneDrawItem::textureLayer`, multiplied in `scene.frag` | Scalar tint always applies; texture optional. |
| **Tangent-space normal** | `SetNormalTexture`, `SetNormalScale` | `normalMapLayer`; derivative-built TBN in `scene.frag` | Respects glTF `normalTexture.scale` via `MaterialGltfExtensions` / push constants. |
| **ORM packed map** | `SetMetallicRoughnessTexture` | `metallicRoughnessMapLayer` | **R** = AO × `occlusionStrength`, **G** = roughness × `roughnessFactor`, **B** = metallic × `metallicFactor` (texture replaces scalar when layer ≥ 0). Occlusion-only textures no longer synthesize fake metallic/roughness. |
| **Emissive** | `SetEmissive` + optional `SetEmissiveTexture` | `emissiveMapLayer`, `emissiveFactor` | Color × intensity × factor; texture RGB multiplies when bound. |
| **glTF factors** | `SetMetallicFactor`, `SetRoughnessFactor`, `SetOcclusionStrength`, `SetEmissiveFactor` | `ModelPushConstants` | Defaults **1**; applied in `scene.frag` with scalars and ORM samples. |
| **Shading model** | `SceneShadingModel::LitPbr` / `ToonCel` | `push.shadingModel` | Toon: banded diffuse, stylized spec, rim; still uses punctual lights + shadow on sun where applicable. |
| **IBL / env reflections** | `SceneRenderParams::iblEnabled`, `iblEnvironmentLayer`, `iblIntensity`, `iblUseHdrSkyEnvironment` | `ubo.iblParams` + `ibl.glsl` + precomputed **BRDF LUT** (`VulkanIblBrdfLut`, descriptor binding **12**) | Lit PBR: GGX-prefiltered equirect specular (split-sum BRDF) for metals; diffuse irradiance from same env. Layer **−1** = procedural hemisphere from ambient colors. When a sky draw has an HDR equirect texture, it is used for **background only** unless `iblUseHdrSkyEnvironment = true` (see `GltfSamples3DDemo`, `TimeOfDayDemo`). |
| **glTF KHR extensions** | `MaterialGltfExtensions` on `MaterialComponent` / `SceneDrawItem` | `gltf_pbr_extensions.glsl` + `ModelPushConstants` | **Clearcoat**, **transmission** (screen-space refract sample of opaque HDR color, binding **13**), **iridescence**, **`KHR_materials_variants`** (runtime variant index on `MultiMaterialComponent`). See [`GLTF_DISPLAY_ROADMAP.md`](GLTF_DISPLAY_ROADMAP.md). |
| **SSAO** | `SceneRenderParams::ssaoEnabled`, `ssaoRadius`, `ssaoBias`, `ssaoStrength` | `post_process.frag` | Screen-space AO after HDR scene pass, before tonemap; see [`LIGHTING_AND_SHADOWS.md`](LIGHTING_AND_SHADOWS.md). |

**Texture budget:** `SceneRenderParams::sceneTextures` holds up to **16** RGBA8 layers (shared array texture). `sceneHdrTextures` holds up to **8** linear float layers (`.hdr` equirect via `StbHdrFloatTextureLoader`). `FindOrAddSceneTexture` deduplicates within a single submit and assigns dense indices 0…N−1 each frame.

**Demonstrator:** shell menu item **“16 — Material ball…”** or **B** from the launcher — [`MaterialShowcase3DDemo`](../include/spark/demo/MaterialShowcase3DDemo.hpp) shows one **LitPbr** sphere whose maps, tint, metallic/roughness, and emissive settings are toggled and adjusted at runtime via keyboard. For a full glTF PBR + HDR IBL scene, see launcher **#21** / hotkey **Q** — [`GltfSamples3DDemo`](../include/spark/demo/GltfSamples3DDemo.hpp) (`DamagedHelmet.glb`, Poly Haven `studio_small_08_1k.hdr` sky dome).

---

## Lighting (today)

| Type | Source | Shadow | Limits / notes |
|------|--------|--------|------------------|
| **Directional** | `DirectionalLightComponent` → submit overrides, or `SceneRenderParams::lightDirectionWorld` (+ color, intensity) | Optional **CSM** (4 cascades) | 2×2 atlas in 2048² shadow map; PCF in `scene.frag`. |
| **Ambient** | `ambientColor` | — | Hemispheric tint hacks exist only inside **toon** path; PBR uses flat ambient × AO when ORM present. |
| **Point** | `PointLightComponent` → `ScenePointLight` | Optional cubemap shadow (`castsShadow`, max **2** active/frame); `SetShadowPriority` when over budget | **256** max (`MaxPointLights`). |
| **Spot** | `SpotLightComponent` → `SceneSpotLight`; axis = object **local −Z** | Optional atlas shadow (`castsShadow`, max **4** active/frame); `SetShadowPriority` | **128** max (`MaxSpotLights`). |

---

## Notable gaps (materials)

Prioritized for a forward PBR renderer of this size:

| Gap | Impact | Typical follow-up |
|-----|--------|---------------------|
| **No sheen / specular-glossiness** | glTF extensions unsupported | Sheen lobe or second workflow enum. |
| **Transmission (advanced)** | Screen-space single-layer refract only; no OIT / thick glass | Multi-pass depth peel or stochastic transparency. |
| **Single UV set** | Second UV from glTF ignored unless mesh path extended | Duplicate attributes or atlas. |

---

## Notable gaps (lights)

| Gap | Impact | Typical follow-up |
|-----|--------|---------------------|
| **Directional light ECS** | `DirectionalLightComponent` overrides submit params when present | Multiple directional lights with blending / priority |
| **No area / line / tube lights** | Architectural interiors harder | LTC rectangles, capsule approximations, or emissive mesh proxies. |
| **IBL (basic)** | Equirect + GGX importance sample + **2D BRDF LUT**; procedural hemisphere by default; HDR sky dome opt-in via `iblUseHdrSkyEnvironment`; float `.hdr` uploads via `sceneHdrTextures` | Offline prefiltered cubemap mips; irradiance volumes. |
| **Punctual shadow quality** | 512² tiles; 2 point + 4 spot cap | Higher-res atlases, EVSM, or temporal filtering. |
| **Contact shadows / volumetric fog** | Small-scale grounding and atmosphere | Screen-space contact trace; height fog or god-ray pass (see roadmap). |

---

## When you extend materials or lights

1. **`SceneRenderParams` / `SceneDrawItem`** — public data model.  
2. **`ModelPushConstants`** (`include/spark/render/scene/VulkanSceneOpaquePass.hpp`) + **`SceneUniformGpu`** (`include/spark/render/scene/VulkanSceneUniformGpu.hpp`) — alignment and `static_assert`s.  
3. **`src/spark/render/core/VulkanRenderer.cpp`** — push / memcpy packing.  
4. **`shaders/scene.vert` / `scene.frag`** — matching `layout` and UBO.  
5. **Recompile SPIR-V** (`glslangValidator` per `CMakeLists.txt`).  
6. **Managed / C ABI** — only if you expose new `ComponentKind` or params through bindings.

---

*Last updated: 2026-08 — glTF KHR clearcoat/transmission/iridescence/variants, normal scale, BRDF LUT, screen-space transmission scratch, SSAO post pass, punctual shadows, clustered forward lights.*
