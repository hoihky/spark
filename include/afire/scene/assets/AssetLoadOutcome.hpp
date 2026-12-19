#pragma once

#include "afire/core/Utf8String.hpp"

namespace Afire {

/** Result of a synchronous asset load (glTF, texture, mesh). */
template<typename T>
struct AssetLoadOutcome {
    bool ok = false;
    Utf8String path;
    Utf8String errorMessage;
    T value{};
};

}  // namespace Afire
