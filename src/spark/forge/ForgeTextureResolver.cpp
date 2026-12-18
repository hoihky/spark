#include "spark/forge/ForgeTextureResolver.hpp"

#include "spark/scene/assets/ScenePathResolver.hpp"

#include <cctype>
#include <cstdio>
#include <cstring>

namespace Spark {
namespace {

[[nodiscard]] bool StartsWithRoot(const char* path, const char* root) noexcept {
    if (path == nullptr || root == nullptr || root[0] == '\0') {
        return false;
    }
    const std::size_t rootLen = std::strlen(root);
    if (std::strncmp(path, root, rootLen) != 0) {
        return false;
    }
    if (path[rootLen] == '\0') {
        return true;
    }
    return path[rootLen] == '/' || path[rootLen] == '\\';
}

[[nodiscard]] bool PathContainsDotDot(const char* path) noexcept {
    if (path == nullptr) {
        return true;
    }
    for (const char* p = path; *p != '\0'; ++p) {
        if (p[0] == '.' && p[1] == '.') {
            const bool leftOk = (p == path) || p[-1] == '/' || p[-1] == '\\';
            const bool rightOk = p[2] == '\0' || p[2] == '/' || p[2] == '\\';
            if (leftOk && rightOk) {
                return true;
            }
        }
    }
    return false;
}

[[nodiscard]] bool HasAllowedImageExtension(const char* path) noexcept {
    if (path == nullptr) {
        return false;
    }
    const char* dot = std::strrchr(path, '.');
    if (dot == nullptr || dot[1] == '\0') {
        return false;
    }
    char ext[8]{};
    std::size_t n = 0;
    for (const char* p = dot + 1; *p != '\0' && n + 1 < sizeof(ext); ++p) {
        ext[n++] = static_cast<char>(std::tolower(static_cast<unsigned char>(*p)));
    }
    ext[n] = '\0';
    return std::strcmp(ext, "png") == 0 || std::strcmp(ext, "jpg") == 0 || std::strcmp(ext, "jpeg") == 0 ||
           std::strcmp(ext, "tga") == 0;
}

[[nodiscard]] Utf8String MakeRelativeUnderRoot(const char* absolute, const char* root) noexcept {
    if (!StartsWithRoot(absolute, root)) {
        return {};
    }
    const std::size_t rootLen = std::strlen(root);
    const char* rel = absolute + rootLen;
    while (*rel == '/' || *rel == '\\') {
        ++rel;
    }
    return Utf8String(rel);
}

}  // namespace

ForgeTextureResolver::Result ForgeTextureResolver::TryLoadAllowlisted(const char* pathOrRelative) noexcept {
    Result out{};
    if (pathOrRelative == nullptr || pathOrRelative[0] == '\0') {
        out.error = Utf8String("paint() path is empty");
        return out;
    }
    if (PathContainsDotDot(pathOrRelative)) {
        out.error = Utf8String("paint() path must not contain '..'");
        return out;
    }
    if (!HasAllowedImageExtension(pathOrRelative)) {
        out.error = Utf8String("paint() allows png/jpg/jpeg/tga only");
        return out;
    }

    const Utf8String resolved = ScenePathResolver::ResolveReadablePath(pathOrRelative);
    if (resolved.IsEmpty()) {
        out.error = Utf8String("paint() texture not found under asset roots");
        return out;
    }
    if (PathContainsDotDot(resolved.CStr())) {
        out.error = Utf8String("paint() resolved path rejected");
        return out;
    }

    const char* assets = ScenePathResolver::AssetsRoot();
    const char* buildAssets = ScenePathResolver::BuildAssetsRoot();
    const bool underAssets = StartsWithRoot(resolved.CStr(), assets);
    const bool underBuild = StartsWithRoot(resolved.CStr(), buildAssets);
    if (!underAssets && !underBuild) {
        out.error = Utf8String("paint() path outside SPARK_ASSETS_DIR / SPARK_BUILD_ASSETS_DIR");
        return out;
    }

    Texture2D tex{};
    if (!Texture2D::TryLoadFromFile(resolved.CStr(), tex, true)) {
        out.error = Utf8String("paint() failed to decode texture");
        return out;
    }

    Utf8String relative = underAssets ? MakeRelativeUnderRoot(resolved.CStr(), assets)
                                      : MakeRelativeUnderRoot(resolved.CStr(), buildAssets);
    if (relative.IsEmpty()) {
        relative = Utf8String(pathOrRelative);
    }

    out.ok = true;
    out.texture = MakeShared<Texture2D>(MoveTemp(tex));
    out.relativePath = MoveTemp(relative);
    return out;
}

}  // namespace Spark
