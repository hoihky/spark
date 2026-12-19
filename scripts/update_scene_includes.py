#!/usr/bin/env python3
"""Update #include paths after scene folder reorganization (historical migration helper).

See docs/SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md for the current submit/spatial layout.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# Longest paths first to avoid partial replacements.
INCLUDE_MAP: list[tuple[str, str]] = [
    ("afire/scene/detail/SceneSubmitDetail.hpp", "afire/scene/submit/detail/SceneSubmitDetail.hpp"),
    ("afire/scene/detail/SceneSubmitLighting.hpp", "afire/scene/submit/detail/SceneSubmitLighting.hpp"),
    ("afire/scene/assets/gltf/GltfAssetBindings.hpp", "afire/scene/assets/gltf/GltfAssetBindings.hpp"),
    ("afire/scene/assets/gltf/GltfRigidLoader.hpp", "afire/scene/assets/gltf/GltfRigidLoader.hpp"),
    ("afire/scene/GameWorldAssetLoader.hpp", "afire/scene/assets/GameWorldAssetLoader.hpp"),
    ("afire/scene/GameWorldAssetCache.hpp", "afire/scene/assets/GameWorldAssetCache.hpp"),
    ("afire/scene/AssetLoadOutcome.hpp", "afire/scene/assets/AssetLoadOutcome.hpp"),
    ("afire/scene/AssetLoadEvents.hpp", "afire/scene/assets/AssetLoadEvents.hpp"),
    ("afire/scene/CachedAssetKind.hpp", "afire/scene/assets/CachedAssetKind.hpp"),
    ("afire/scene/CharacterCameraRig.hpp", "afire/scene/camera/CharacterCameraRig.hpp"),
    ("afire/scene/TerrainGeneratorSettings.hpp", "afire/scene/mesh/TerrainGeneratorSettings.hpp"),
    ("afire/scene/TerrainMeshGenerator.hpp", "afire/scene/mesh/TerrainMeshGenerator.hpp"),
    ("afire/scene/MaterialAssetLoader.hpp", "afire/scene/material/MaterialAssetLoader.hpp"),
    ("afire/scene/ITextureBlockCompressor.hpp", "afire/scene/texture/ITextureBlockCompressor.hpp"),
    ("afire/scene/TextureBlockCompression.hpp", "afire/scene/texture/TextureBlockCompression.hpp"),
    ("afire/scene/TextureBlockCompressor.hpp", "afire/scene/texture/TextureBlockCompressor.hpp"),
    ("afire/scene/StbImageTextureLoader.hpp", "afire/scene/texture/StbImageTextureLoader.hpp"),
    ("afire/scene/SceneDrawableFrustumSink.hpp", "afire/scene/core/SceneDrawableFrustumSink.hpp"),
    ("afire/scene/ScenePartitionKind.hpp", "afire/scene/core/ScenePartitionKind.hpp"),
    ("afire/scene/SceneSpriteTileCull.hpp", "afire/scene/submit/SceneSpriteTileCull.hpp"),
    ("afire/scene/SceneTextureAtlas.hpp", "afire/scene/texture/SceneTextureAtlas.hpp"),
    ("afire/scene/SceneInstanceId.hpp", "afire/scene/core/load/SceneInstanceId.hpp"),
    ("afire/scene/DrawableSortResolver.hpp", "afire/scene/submit/DrawableSortResolver.hpp"),
    ("afire/scene/RenderLayerRegistry.hpp", "afire/scene/submit/RenderLayerRegistry.hpp"),
    ("afire/scene/SceneTilemapSubmit.hpp", "afire/scene/submit/SceneTilemapSubmit.hpp"),
    ("afire/scene/Ktx2TextureLoader.hpp", "afire/scene/texture/Ktx2TextureLoader.hpp"),
    ("afire/scene/GltfAssetBindings.hpp", "afire/scene/assets/gltf/GltfAssetBindings.hpp"),
    ("afire/scene/TextureLoadOptions.hpp", "afire/scene/texture/TextureLoadOptions.hpp"),
    ("afire/scene/TextureMipLevel.hpp", "afire/scene/texture/TextureMipLevel.hpp"),
    ("afire/scene/TextureMipChain.hpp", "afire/scene/texture/TextureMipChain.hpp"),
    ("afire/scene/SceneTileAtlas.hpp", "afire/scene/texture/SceneTileAtlas.hpp"),
    ("afire/scene/MaterialAsset.hpp", "afire/scene/material/MaterialAsset.hpp"),
    ("afire/scene/GltfRigidLoader.hpp", "afire/scene/assets/gltf/GltfRigidLoader.hpp"),
    ("afire/scene/DrawableSortKey.hpp", "afire/scene/submit/DrawableSortKey.hpp"),
    ("afire/scene/SceneManager.hpp", "afire/scene/core/load/SceneManager.hpp"),
    ("afire/scene/core/SceneInstanceId.hpp", "afire/scene/core/load/SceneInstanceId.hpp"),
    ("afire/scene/core/SceneInstanceTracker.hpp", "afire/scene/core/load/SceneInstanceTracker.hpp"),
    ("afire/scene/core/SceneManager.hpp", "afire/scene/core/load/SceneManager.hpp"),
    ("afire/scene/core/SceneLoadSession.hpp", "afire/scene/core/load/SceneLoadSession.hpp"),
    ("afire/scene/core/SceneSpawn.hpp", "afire/scene/core/spawn/SceneSpawn.hpp"),
    ("afire/scene/core/SceneSpawn2D.hpp", "afire/scene/core/spawn/SceneSpawn2D.hpp"),
    ("afire/scene/core/SpawnPointService.hpp", "afire/scene/core/spawn/SpawnPointService.hpp"),
    ("afire/scene/core/SpawnPoint2DService.hpp", "afire/scene/core/spawn/SpawnPoint2DService.hpp"),
    ("afire/scene/ITextureLoader.hpp", "afire/scene/texture/ITextureLoader.hpp"),
    ("afire/scene/MeshRaycast.hpp", "afire/scene/mesh/MeshRaycast.hpp"),
    ("afire/scene/SceneRaycast.hpp", "afire/scene/query/SceneRaycast.hpp"),
    ("afire/scene/SceneSubmit.hpp", "afire/scene/submit/SceneSubmit.hpp"),
    ("afire/scene/RenderVolumes.hpp", "afire/scene/volume/RenderVolumes.hpp"),
    ("afire/scene/VolumeRegions.hpp", "afire/scene/volume/VolumeRegions.hpp"),
    ("afire/scene/RenderLayerId.hpp", "afire/scene/submit/RenderLayerId.hpp"),
    ("afire/scene/SkinnedMesh.hpp", "afire/scene/mesh/SkinnedMesh.hpp"),
    ("afire/scene/TextureFormat.hpp", "afire/scene/texture/TextureFormat.hpp"),
    ("afire/scene/TextureLoader.hpp", "afire/scene/texture/TextureLoader.hpp"),
    ("afire/scene/GltfMaterial.hpp", "afire/scene/material/GltfMaterial.hpp"),
    ("afire/scene/MeshSubmesh.hpp", "afire/scene/mesh/MeshSubmesh.hpp"),
    ("afire/scene/GameWorld.hpp", "afire/scene/core/GameWorld.hpp"),
    ("afire/scene/Texture2D.hpp", "afire/scene/texture/Texture2D.hpp"),
    ("afire/scene/FlyCamera.hpp", "afire/scene/camera/FlyCamera.hpp"),
    ("afire/scene/Camera2D.hpp", "afire/scene/camera/Camera2D.hpp"),
    ("afire/scene/Camera.hpp", "afire/scene/camera/Camera.hpp"),
    ("afire/scene/Mesh.hpp", "afire/scene/mesh/Mesh.hpp"),
    ("afire/scene/Scene.hpp", "afire/scene/core/Scene.hpp"),
]

CMAKE_MAP: list[tuple[str, str]] = [
    ("src/afire/scene/serialization/", "src/afire/scene/serialization/"),
    ("src/afire/scene/tilemap/", "src/afire/scene/tilemap/"),
    ("src/afire/scene/detail/", "src/afire/scene/submit/detail/"),
    ("src/afire/scene/assets/gltf/", "src/afire/scene/assets/gltf/"),
    ("src/afire/scene/GameWorldAssetLoader.cpp", "src/afire/scene/assets/GameWorldAssetLoader.cpp"),
    ("src/afire/scene/GameWorldAssetCache.cpp", "src/afire/scene/assets/GameWorldAssetCache.cpp"),
    ("src/afire/scene/CharacterCameraRig.cpp", "src/afire/scene/camera/CharacterCameraRig.cpp"),
    ("src/afire/scene/TerrainMeshGenerator.cpp", "src/afire/scene/mesh/TerrainMeshGenerator.cpp"),
    ("src/afire/scene/MaterialAssetLoader.cpp", "src/afire/scene/material/MaterialAssetLoader.cpp"),
    ("src/afire/scene/skinned_mesh_gltf.cpp", "src/afire/scene/mesh/skinned_mesh_gltf.cpp"),
    ("src/afire/scene/SceneSpriteTileCull.cpp", "src/afire/scene/submit/SceneSpriteTileCull.cpp"),
    ("src/afire/scene/StbImageTextureLoader.cpp", "src/afire/scene/texture/StbImageTextureLoader.cpp"),
    ("src/afire/scene/TextureBlockCompressor.cpp", "src/afire/scene/texture/TextureBlockCompressor.cpp"),
    ("src/afire/scene/SceneDrawableFrustumSink.hpp", "src/afire/scene/core/SceneDrawableFrustumSink.hpp"),
    ("src/afire/scene/SceneSubmitDrawPartition.cpp", "src/afire/scene/submit/SceneSubmitDrawPartition.cpp"),
    ("src/afire/scene/SceneSubmitMaterial.cpp", "src/afire/scene/submit/SceneSubmitMaterial.cpp"),
    ("src/afire/scene/SceneSubmitLighting.cpp", "src/afire/scene/submit/SceneSubmitLighting.cpp"),
    ("src/afire/scene/DrawableSortResolver.cpp", "src/afire/scene/submit/DrawableSortResolver.cpp"),
    ("src/afire/scene/RenderLayerRegistry.cpp", "src/afire/scene/submit/RenderLayerRegistry.cpp"),
    ("src/afire/scene/SceneTextureAtlas.cpp", "src/afire/scene/texture/SceneTextureAtlas.cpp"),
    ("src/afire/scene/Ktx2TextureLoader.cpp", "src/afire/scene/texture/Ktx2TextureLoader.cpp"),
    ("src/afire/scene/SceneTilemapSubmit.cpp", "src/afire/scene/submit/SceneTilemapSubmit.cpp"),
    ("src/afire/scene/GltfAssetBindings.cpp", "src/afire/scene/assets/gltf/GltfAssetBindings.cpp"),
    ("src/afire/scene/MaterialAsset.cpp", "src/afire/scene/material/MaterialAsset.cpp"),
    ("src/afire/scene/SceneSpatialCull.cpp", "src/afire/scene/submit/SceneSpatialCull.cpp"),
    ("src/afire/scene/GltfRigidLoader.cpp", "src/afire/scene/assets/gltf/GltfRigidLoader.cpp"),
    ("src/afire/scene/TextureMipChain.cpp", "src/afire/scene/texture/TextureMipChain.cpp"),
    ("src/afire/scene/TextureMipLevel.cpp", "src/afire/scene/texture/TextureMipLevel.cpp"),
    ("src/afire/scene/SceneTileAtlas.cpp", "src/afire/scene/texture/SceneTileAtlas.cpp"),
    ("src/afire/scene/stb_image_impl.cpp", "src/afire/scene/texture/stb_image_impl.cpp"),
    ("src/afire/scene/TextureFormat.cpp", "src/afire/scene/texture/TextureFormat.cpp"),
    ("src/afire/scene/VolumeRegions.cpp", "src/afire/scene/volume/VolumeRegions.cpp"),
    ("src/afire/scene/RenderVolumes.cpp", "src/afire/scene/volume/RenderVolumes.cpp"),
    ("src/afire/scene/SceneManager.cpp", "src/afire/scene/core/load/SceneManager.cpp"),
    ("src/afire/scene/core/SceneManager.cpp", "src/afire/scene/core/load/SceneManager.cpp"),
    ("src/afire/scene/core/SceneSpawn.cpp", "src/afire/scene/core/spawn/SceneSpawn.cpp"),
    ("src/afire/scene/SceneSubmit.cpp", "src/afire/scene/submit/SceneSubmit.cpp"),
    ("src/afire/scene/SceneRaycast.cpp", "src/afire/scene/query/SceneRaycast.cpp"),
    ("src/afire/scene/MeshRaycast.cpp", "src/afire/scene/mesh/MeshRaycast.cpp"),
    ("src/afire/scene/GltfMaterial.cpp", "src/afire/scene/material/GltfMaterial.cpp"),
    ("src/afire/scene/SpatialMath.cpp", "src/afire/scene/query/SpatialMath.cpp"),
    ("src/afire/scene/cgltf_impl.cpp", "src/afire/scene/assets/gltf/cgltf_impl.cpp"),
    ("src/afire/scene/TextureLoader.cpp", "src/afire/scene/texture/TextureLoader.cpp"),
    ("src/afire/scene/SkinnedMesh.cpp", "src/afire/scene/mesh/SkinnedMesh.cpp"),
    ("src/afire/scene/mesh_gltf.cpp", "src/afire/scene/mesh/mesh_gltf.cpp"),
    ("src/afire/scene/Texture2D.cpp", "src/afire/scene/texture/Texture2D.cpp"),
    ("src/afire/scene/FlyCamera.cpp", "src/afire/scene/camera/FlyCamera.cpp"),
    ("src/afire/scene/Camera2D.cpp", "src/afire/scene/camera/Camera2D.cpp"),
    ("src/afire/scene/Camera.cpp", "src/afire/scene/camera/Camera.cpp"),
    ("src/afire/scene/GameWorld.cpp", "src/afire/scene/core/GameWorld.cpp"),
    ("src/afire/scene/Mesh.cpp", "src/afire/scene/mesh/Mesh.cpp"),
]

INCLUDE_MAP.sort(key=lambda pair: len(pair[0]), reverse=True)
CMAKE_MAP.sort(key=lambda pair: len(pair[0]), reverse=True)

TEXT_SUFFIXES = {".hpp", ".cpp", ".cmake", ".txt", ".md", ".inl"}


def patch_file(path: Path, replacements: list[tuple[str, str]]) -> bool:
    try:
        text = path.read_text(encoding="utf-8")
    except UnicodeDecodeError:
        return False
    original = text
    for old, new in replacements:
        text = text.replace(old, new)
    if text != original:
        path.write_text(text, encoding="utf-8")
        return True
    return False


def main() -> int:
    changed = 0
    for path in ROOT.rglob("*"):
        if not path.is_file():
            continue
        if path.suffix not in TEXT_SUFFIXES:
            continue
        if ".git" in path.parts or "cmake-build" in path.parts:
            continue
        replacements = INCLUDE_MAP
        if path.name == "CMakeLists.txt" or path.suffix == ".cmake":
            replacements = INCLUDE_MAP + CMAKE_MAP
        if patch_file(path, replacements):
            changed += 1
            print(f"updated: {path.relative_to(ROOT)}")
    print(f"Done. {changed} files updated.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
