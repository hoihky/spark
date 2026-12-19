#include "afire/scene/material/MaterialLibraryBinding.hpp"

#include "afire/scene/assets/CachedAssetKind.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/material/MaterialAsset.hpp"

namespace Afire {

void MaterialLibraryBinding::Assign(GameWorld& world, const char* assetKey) {
    Release(world);
    key = (assetKey != nullptr && assetKey[0] != '\0') ? Utf8String(assetKey) : Utf8String{};
    if (key.IsEmpty()) {
        pendingApply = false;
        return;
    }
    world.Assets().RetainAsset(CachedAssetKind::Material, key.CStr());
    pendingApply = true;
    if (world.Assets().TryGetMaterialByKeyOrPath(key.CStr()) == nullptr) {
        world.Assets().RequestMaterial(key.CStr());
    }
}

void MaterialLibraryBinding::Retain(GameWorld& world, const char* assetKey) {
    Release(world);
    key = (assetKey != nullptr && assetKey[0] != '\0') ? Utf8String(assetKey) : Utf8String{};
    pendingApply = false;
    if (!key.IsEmpty()) {
        world.Assets().RetainAsset(CachedAssetKind::Material, key.CStr());
    }
}

void MaterialLibraryBinding::Release(GameWorld& world) {
    if (!key.IsEmpty()) {
        world.Assets().ReleaseAsset(CachedAssetKind::Material, key.CStr());
        key = {};
    }
    pendingApply = false;
}

bool MaterialLibraryBinding::TryApply(GameWorld& world, const ApplyFn& applyFn) {
    if (!pendingApply || key.IsEmpty() || !applyFn) {
        return false;
    }
    if (const MaterialAsset* asset = world.Assets().TryGetMaterialByKeyOrPath(key.CStr())) {
        applyFn(*asset);
        pendingApply = false;
        return true;
    }
    return false;
}

}  // namespace Afire
