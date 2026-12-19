#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/scene/render/RenderTextureFormat.hpp"

#include <cstdint>

namespace Afire {

/** Creation parameters for an offscreen color (+ optional depth) render target. */
struct RenderTextureDesc {
    std::uint32_t width = 1;
    std::uint32_t height = 1;
    RenderTextureFormat colorFormat = RenderTextureFormat::HdrRGBA16Float;
    bool includeDepth = true;
    Utf8String name{};
};

}  // namespace Afire
