#pragma once

#include "afire/core/SharedPtr.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace Afire {

/**
 * Resolves Forge <c>paint(path)</c> against asset roots with an image extension
 * allowlist. Rejects paths that escape <c>AFIRE_ASSETS_DIR</c> /
 * <c>AFIRE_BUILD_ASSETS_DIR</c>.
 */
class ForgeTextureResolver final {
public:
    struct Result {
        bool ok = false;
        SharedPtr<Texture2D> texture;
        Utf8String relativePath;
        Utf8String error;
    };

    [[nodiscard]] static Result TryLoadAllowlisted(const char* pathOrRelative) noexcept;

private:
    ForgeTextureResolver() = delete;
};

}  // namespace Afire
