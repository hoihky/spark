#pragma once

#include "spark/core/SharedPtr.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/scene/texture/Texture2D.hpp"

namespace Spark {

/**
 * Resolves Forge <c>paint(path)</c> against asset roots with an image extension
 * allowlist. Rejects paths that escape <c>SPARK_ASSETS_DIR</c> /
 * <c>SPARK_BUILD_ASSETS_DIR</c>.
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

}  // namespace Spark
