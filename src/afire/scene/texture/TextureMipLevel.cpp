#include "afire/scene/texture/TextureMipLevel.hpp"

#include "afire/core/Utility.hpp"

namespace Afire {

TextureMipLevel::TextureMipLevel(
        const std::uint32_t levelWidth,
        const std::uint32_t levelHeight,
        Array<std::uint8_t> levelBytes)
        : width(levelWidth), height(levelHeight), bytes(MoveTemp(levelBytes)) {}

}  // namespace Afire
