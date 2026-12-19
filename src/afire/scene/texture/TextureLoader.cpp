#include "afire/scene/texture/TextureLoader.hpp"

#include "afire/scene/texture/Ktx2TextureLoader.hpp"
#include "afire/scene/texture/StbHdrFloatTextureLoader.hpp"
#include "afire/scene/texture/StbImageTextureLoader.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/scene/texture/TextureLoadOptions.hpp"

namespace Afire {

namespace {

const Ktx2TextureLoader& Ktx2Loader() {
    static const Ktx2TextureLoader loader;
    return loader;
}

const StbImageTextureLoader& StbLoader() {
    static const StbImageTextureLoader loader;
    return loader;
}

const StbHdrFloatTextureLoader& HdrLoader() {
    static const StbHdrFloatTextureLoader loader;
    return loader;
}

}  // namespace

bool TextureLoader::LoadFromFile(const char* path, Texture2D& out, const bool flipVerticalOnLoad) {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    if (Ktx2Loader().CanLoad(path)) {
        return Ktx2Loader().Load(path, out, TextureLoadOptions{}.SetFlipVerticalOnLoad(flipVerticalOnLoad));
    }
    if (HdrLoader().CanLoad(path)) {
        return HdrLoader().Load(path, out, TextureLoadOptions{}.SetFlipVerticalOnLoad(flipVerticalOnLoad));
    }
    return StbLoader().Load(path, out, TextureLoadOptions{}.SetFlipVerticalOnLoad(flipVerticalOnLoad));
}

bool TextureLoader::LoadFromKtx2File(const char* path, Texture2D& out) {
    return Ktx2TextureLoader::LoadFromFile(path, out);
}

bool TextureLoader::LoadFromMemory(
        const std::uint8_t* bytes,
        const std::size_t byteCount,
        Texture2D& out,
        const char* debugName) {
    return StbImageTextureLoader::LoadFromMemory(bytes, byteCount, out, debugName);
}

}  // namespace Afire
