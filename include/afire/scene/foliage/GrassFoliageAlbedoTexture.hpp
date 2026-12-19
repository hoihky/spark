#pragma once

#include "afire/core/SharedPtr.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace Afire {

/** Procedural vertical grass blade albedo + alpha (for foliage alpha test). */
class GrassFoliageAlbedoTexture {
public:
    [[nodiscard]] static SharedPtr<Texture2D> CreateSharedBladeAlbedo();
};

}  // namespace Afire
