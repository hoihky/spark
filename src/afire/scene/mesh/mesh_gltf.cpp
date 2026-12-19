#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/material/GltfMaterial.hpp"
#include "afire/scene/assets/gltf/GltfRigidLoader.hpp"
#include "afire/scene/texture/Texture2D.hpp"

#include "afire/core/SharedPtr.hpp"

namespace Afire {

bool Mesh::TryLoadFromGltf(
        const char* path,
        Mesh& outMesh,
        SharedPtr<Texture2D>* outBaseColor,
        GltfMaterialDesc* outMaterial,
        Array<GltfMaterialDesc>* outMaterials) {
    GltfRigidLoadResult result{};
    if (!GltfRigidLoader{}.LoadFromFile(path, result) || !result.mesh) {
        return false;
    }
    outMesh = *result.mesh;
    if (outMaterials != nullptr) {
        *outMaterials = result.materials;
    }
    if (outMaterial != nullptr || outBaseColor != nullptr) {
        const GltfMaterialDesc& primary =
                result.materials.IsEmpty() ? GltfMaterialDesc{} : result.materials[0];
        if (outMaterial != nullptr) {
            *outMaterial = primary;
        }
        if (outBaseColor != nullptr) {
            *outBaseColor = primary.baseColor;
        }
    }
    return true;
}

}  // namespace Afire
