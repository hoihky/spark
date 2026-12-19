#pragma once

#include "afire/core/Array.hpp"
#include "afire/scene/texture/TextureFormat.hpp"

#include <cstdint>

namespace Afire {

/** Strategy interface for encoding one RGBA8 mip into a block-compressed payload. */
class ITextureBlockCompressor {
public:
    virtual ~ITextureBlockCompressor() = default;

    [[nodiscard]] virtual TexturePixelFormat GetFormat() const noexcept = 0;
    [[nodiscard]] virtual bool CompressMip(
            const std::uint8_t* rgba,
            std::uint32_t width,
            std::uint32_t height,
            Array<std::uint8_t>& outBlocks) = 0;
};

}  // namespace Afire
