#pragma once

#include "afire/core/Utf8String.hpp"

namespace Afire {

/** Returns true when <c>path</c> can be opened for read. */
[[nodiscard]] bool TilemapFileExists(const char* path) noexcept;

/**
 * Finds a readable file: absolute/relative as given, then under <c>AFIRE_ASSETS_DIR</c>,
 * <c>AFIRE_BUILD_ASSETS_DIR</c>, and common <c>assets/</c> fallbacks.
 */
[[nodiscard]] Utf8String ResolveTilemapAssetPath(const char* relativeOrAbsolutePath) noexcept;

}  // namespace Afire
