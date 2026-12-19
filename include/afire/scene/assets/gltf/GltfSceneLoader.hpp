#pragma once

#include "afire/scene/assets/AssetLoadOutcome.hpp"
#include "afire/scene/assets/gltf/GltfSceneDocument.hpp"

namespace Afire {

/** Parses rigid glTF files into a reusable <c>GltfSceneDocument</c> (meshes in local space). */
class GltfSceneLoader {
public:
    [[nodiscard]] static AssetLoadOutcome<GltfSceneDocument> TryLoadFromFile(const char* path) noexcept;
};

}  // namespace Afire
