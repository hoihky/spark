#include "afire/platform/NativeFilePicker.hpp"

namespace Afire {

#if !defined(AFIRE_PLATFORM_APPLE)

bool NativeFilePicker::TryPickGltfFile(Utf8String& /*outAbsolutePath*/) noexcept {
    return false;
}

bool NativeFilePicker::TryPickProjectFolder(Utf8String& /*outAbsolutePath*/) noexcept {
    return false;
}

bool NativeFilePicker::TryPickSaveProjectFolder(Utf8String& /*outAbsolutePath*/) noexcept {
    return false;
}

bool NativeFilePicker::TryPickSaveAfireSceneFile(
        Utf8String& /*outAbsolutePath*/,
        const char* /*suggestedFileName*/,
        const char* /*defaultDirectory*/) noexcept {
    return false;
}

bool NativeFilePicker::TryPickOpenAfireSceneFile(
        Utf8String& /*outAbsolutePath*/,
        const char* /*defaultDirectory*/) noexcept {
    return false;
}

#endif

}  // namespace Afire
