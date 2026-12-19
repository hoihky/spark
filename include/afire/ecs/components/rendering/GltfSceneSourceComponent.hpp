#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameComponent.hpp"

namespace Afire {

/**
 * References a glTF scene asset for prefab expansion.
 * Serialized as <c>gltf_scene</c>; expanded at load time via <c>GltfSceneImporter</c>.
 */
class GltfSceneSourceComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::GltfSceneSource;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] const Utf8String& GetGltfAssetRel() const noexcept { return gltfAssetRel; }
    void SetGltfAssetRel(const char* path) noexcept { gltfAssetRel = Utf8String(path != nullptr ? path : ""); }

private:
    Utf8String gltfAssetRel{};
};

}  // namespace Afire
