#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/scene/assets/AssetLoadOutcome.hpp"
#include "afire/scene/vfx/VfxAsset.hpp"

namespace Afire {

class GameWorldAssetCache;

/** Loads and saves <c>.afirevfx</c> effect library files. */
class VfxAssetLoader {
public:
    [[nodiscard]] static AssetLoadOutcome<VfxAsset> TryLoadFromFile(
            const char* path,
            GameWorldAssetCache& cache);

    [[nodiscard]] static bool TrySaveToFile(const char* path, const VfxAsset& asset, const char* relativeToDir = nullptr);

    [[nodiscard]] static Utf8String ResolveReadablePath(const char* keyOrPath);
};

}  // namespace Afire
