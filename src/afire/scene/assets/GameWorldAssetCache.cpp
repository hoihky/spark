#include "afire/scene/assets/GameWorldAssetCache.hpp"
#include "afire/scene/assets/GltfAssetPathResolver.hpp"
#include "afire/scene/assets/gltf/GltfContentClassifier.hpp"
#include "afire/scene/material/GltfMaterial.hpp"
#include "afire/scene/assets/gltf/GltfRigidLoader.hpp"
#include "afire/scene/assets/gltf/GltfSceneLoader.hpp"
#include "afire/core/UniquePtr.hpp"
#include "afire/scene/material/MaterialAsset.hpp"
#include "afire/scene/material/MaterialAssetLoader.hpp"

#include "afire/animation/Skeleton.hpp"
#include "afire/scene/assets/gltf/GltfSkinnedLoadValidator.hpp"
#include "afire/core/Utility.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/mesh/SkinnedMesh.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace Afire {

GameWorldAssetCache::GameWorldAssetCache() : lifetimeToken(MakeShared<AssetCacheLifetimeToken>()) {}

GameWorldAssetCache::~GameWorldAssetCache() {
    ExpireLifetime();
}

void GameWorldAssetCache::ExpireLifetime() noexcept {
    lifetimeToken.Reset();
}

void GameWorldAssetCache::RecordSyncLoadError(const char* path, const Utf8String& message) {
    if (path == nullptr || path[0] == '\0') {
        return;
    }
    syncLoadErrors.Add(Utf8String(path), message);
}

void GameWorldAssetCache::ClearSyncLoadError(const char* path) {
    if (path == nullptr || path[0] == '\0') {
        return;
    }
    syncLoadErrors.Remove(Utf8String(path));
}

Utf8String GameWorldAssetCache::GetSyncLoadError(const char* path) const {
    if (path == nullptr || path[0] == '\0') {
        return {};
    }
    if (const Utf8String* err = syncLoadErrors.Find(Utf8String(path))) {
        return *err;
    }
    return {};
}

namespace {

bool IsRegularFile(const char* path) noexcept {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    struct stat st {};
    if (stat(path, &st) != 0) {
        return false;
    }
    return S_ISREG(st.st_mode);
}

void RegisterMaterialTextures(GameWorldAssetCache& cache, const MaterialAsset& material) {
    auto registerOne = [&](const SharedPtr<Texture2D>& tex) {
        if (tex) {
            cache.RegisterTexture(tex, tex->GetName().CStr());
        }
    };
    registerOne(material.baseColor);
    registerOne(material.normalMap);
    registerOne(material.metallicRoughness);
    registerOne(material.emissiveMap);
}

void RegisterMaterialTextures(GameWorldAssetCache& cache, const GltfMaterialDesc& material) {
    auto registerOne = [&](const SharedPtr<Texture2D>& tex) {
        if (tex) {
            cache.RegisterTexture(tex, tex->GetName().CStr());
        }
    };
    registerOne(material.baseColor);
    registerOne(material.normalMap);
    registerOne(material.metallicRoughness);
    registerOne(material.emissiveMap);
}

void RegisterAllMaterialTextures(GameWorldAssetCache& cache, const GltfAsset& asset) {
    for (std::size_t i = 0; i < asset.materials.GetSize(); ++i) {
        RegisterMaterialTextures(cache, asset.materials[i]);
    }
}

void RegisterAllMaterialTextures(GameWorldAssetCache& cache, const SkinnedGltfAsset& asset) {
    for (std::size_t i = 0; i < asset.materials.GetSize(); ++i) {
        RegisterMaterialTextures(cache, asset.materials[i]);
    }
}

void RegisterAllMaterialTextures(GameWorldAssetCache& cache, const GltfSceneDocument& document) {
    for (std::size_t i = 0; i < document.materials.GetSize(); ++i) {
        RegisterMaterialTextures(cache, document.materials[i]);
    }
}

[[nodiscard]] bool PathEndsWithInsensitive(const char* path, const char* suffix) {
    if (path == nullptr || suffix == nullptr) {
        return false;
    }
    const std::size_t lp = std::strlen(path);
    const std::size_t ls = std::strlen(suffix);
    if (lp < ls) {
        return false;
    }
    for (std::size_t i = 0; i < ls; ++i) {
        char a = path[lp - ls + i];
        char b = suffix[i];
        if (a >= 'A' && a <= 'Z') {
            a = static_cast<char>(a - 'A' + 'a');
        }
        if (b >= 'A' && b <= 'Z') {
            b = static_cast<char>(b - 'A' + 'a');
        }
        if (a != b) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool IsGltfPath(const char* path) {
    return PathEndsWithInsensitive(path, ".glb") || PathEndsWithInsensitive(path, ".gltf");
}

}  // namespace

void GameWorldAssetCache::RegisterGltfMaterialsInLibrary(
        const char* gltfPath,
        const Array<GltfMaterialDesc>& materials,
        const GltfMaterialDesc* legacyMaterial) {
    if (gltfPath == nullptr || gltfPath[0] == '\0') {
        return;
    }
    auto registerOne = [&](const GltfMaterialDesc& source, const std::size_t index) {
        MaterialAsset libraryMaterial{};
        libraryMaterial.CopyFromGltfMaterial(source);
        libraryMaterial.name = MaterialAssetLoader::MakeGltfMaterialLibraryKey(gltfPath, index);
        RegisterMaterial(libraryMaterial, libraryMaterial.name.CStr());
    };
    if (!materials.IsEmpty()) {
        for (std::size_t i = 0; i < materials.GetSize(); ++i) {
            registerOne(materials[i], i);
        }
        return;
    }
    if (legacyMaterial != nullptr && legacyMaterial->HasAnyTexture()) {
        registerOne(*legacyMaterial, 0);
    }
}

SharedPtr<Mesh> GameWorldAssetCache::LoadMesh(const char* path) {
    return TryLoadMesh(path).value;
}

AssetLoadOutcome<SharedPtr<Mesh>> GameWorldAssetCache::TryLoadMesh(const char* path) {
    AssetLoadOutcome<SharedPtr<Mesh>> outcome{};
    if (path != nullptr) {
        outcome.path = Utf8String(path);
    }
    if (path == nullptr || path[0] == '\0') {
        outcome.errorMessage = Utf8String("Empty mesh path");
        return outcome;
    }
    if (IsGltfPath(path)) {
        const AssetLoadOutcome<GltfAsset> gltf = TryLoadGltf(path);
        outcome.ok = gltf.ok && static_cast<bool>(gltf.value.mesh);
        outcome.errorMessage = gltf.errorMessage;
        outcome.value = gltf.value.mesh;
        if (outcome.ok) {
            ClearSyncLoadError(path);
        } else if (outcome.errorMessage.IsEmpty()) {
            outcome.errorMessage = Utf8String("glTF mesh load returned empty mesh: ");
            outcome.errorMessage.AppendUtf8(path);
            RecordSyncLoadError(path, outcome.errorMessage);
        }
        return outcome;
    }
    const Utf8String key(path);
    if (const SharedPtr<Mesh>* cached = meshCache.Find(key)) {
        ClearSyncLoadError(path);
        outcome.ok = true;
        outcome.value = *cached;
        return outcome;
    }
    auto mesh = MakeShared<Mesh>(Utf8String(path));
    if (!Mesh::TryLoadFromObj(path, *mesh)) {
        outcome.errorMessage = Utf8String("Failed to load OBJ mesh: ");
        outcome.errorMessage.AppendUtf8(path);
        RecordSyncLoadError(path, outcome.errorMessage);
        std::fprintf(stderr, "Afire: LoadMesh failed: %s\n", outcome.errorMessage.CStr());
        return outcome;
    }
    meshCache.Add(key, mesh);
    EnsureInitialRetainCount(CachedAssetKind::Mesh, key);
    ClearSyncLoadError(path);
    outcome.ok = true;
    outcome.value = mesh;
    return outcome;
}

GltfAsset GameWorldAssetCache::LoadGltf(const char* path) {
    return TryLoadGltf(path).value;
}

AssetLoadOutcome<GltfAsset> GameWorldAssetCache::TryLoadGltf(const char* path) {
    AssetLoadOutcome<GltfAsset> outcome{};
    if (path != nullptr) {
        outcome.path = Utf8String(path);
    }
    if (path == nullptr || path[0] == '\0') {
        outcome.errorMessage = Utf8String("Empty glTF path");
        return outcome;
    }
    const Utf8String key(path);
    if (const GltfAsset* cached = gltfCache.Find(key)) {
        ClearSyncLoadError(path);
        outcome.ok = true;
        outcome.value = *cached;
        return outcome;
    }
    const GltfContentClassifier::ProbeResult probe = GltfContentClassifier::ProbeFile(path);
    if (probe.parseOk && probe.kind == GltfContentKind::Skinned) {
        outcome.errorMessage = Utf8String(
                "glTF contains skinned mesh; use LoadSkinnedGltf or GltfAssetBinder::BindFromPath");
        RecordSyncLoadError(path, outcome.errorMessage);
        return outcome;
    }
    GltfRigidLoadResult loaded{};
    if (!GltfRigidLoader{}.LoadFromFile(path, loaded) || !loaded.mesh) {
        outcome.errorMessage = loaded.errorMessage.IsEmpty() ? Utf8String("Failed to load glTF mesh") : loaded.errorMessage;
        RecordSyncLoadError(path, outcome.errorMessage);
        std::fprintf(stderr, "Afire: LoadGltf failed: %s\n", outcome.errorMessage.CStr());
        return outcome;
    }
    GltfAsset asset{};
    asset.mesh = loaded.mesh;
    asset.materials = loaded.materials;
    asset.materialVariantNames = loaded.materialVariantNames;
    RegisterAllMaterialTextures(*this, asset);
    Utf8String libraryKey(path);
    Utf8String relativeKey{};
    if (GltfAssetPathResolver::TryMakeAssetsRelative(path, relativeKey)) {
        libraryKey = MoveTemp(relativeKey);
    }
    RegisterGltfMaterialsInLibrary(
            libraryKey.CStr(),
            asset.materials,
            asset.materials.IsEmpty() ? nullptr : &asset.materials[0]);
    gltfCache.Add(key, asset);
    EnsureInitialRetainCount(CachedAssetKind::Gltf, key);
    ClearSyncLoadError(path);
    outcome.ok = true;
    outcome.value = asset;
    return outcome;
}

void GameWorldAssetCache::RegisterGltf(const GltfAsset& asset, const char* cacheKey) {
    if (!asset.mesh || cacheKey == nullptr || cacheKey[0] == '\0') {
        return;
    }
    GltfAsset stored = asset;
    gltfCache.Add(Utf8String(cacheKey), stored);
    EnsureInitialRetainCount(CachedAssetKind::Gltf, Utf8String(cacheKey));
    RegisterAllMaterialTextures(*this, stored);
    RegisterGltfMaterialsInLibrary(
            cacheKey, stored.materials, stored.materials.IsEmpty() ? nullptr : &stored.materials[0]);
}

GltfSceneDocument GameWorldAssetCache::LoadGltfScene(const char* path) {
    return TryLoadGltfScene(path).value;
}

AssetLoadOutcome<GltfSceneDocument> GameWorldAssetCache::TryLoadGltfScene(const char* path) {
    AssetLoadOutcome<GltfSceneDocument> outcome{};
    if (path != nullptr) {
        outcome.path = Utf8String(path);
    }
    if (path == nullptr || path[0] == '\0') {
        outcome.errorMessage = Utf8String("Empty glTF scene path");
        return outcome;
    }
    const Utf8String key(path);
    if (const GltfSceneDocument* cached = gltfSceneCache.Find(key)) {
        ClearSyncLoadError(path);
        outcome.ok = true;
        outcome.value = *cached;
        return outcome;
    }
    AssetLoadOutcome<GltfSceneDocument> loaded = GltfSceneLoader::TryLoadFromFile(path);
    if (!loaded.ok) {
        outcome.errorMessage = loaded.errorMessage.IsEmpty() ? Utf8String("Failed to load glTF scene") : loaded.errorMessage;
        RecordSyncLoadError(path, outcome.errorMessage);
        std::fprintf(stderr, "Afire: LoadGltfScene failed: %s\n", outcome.errorMessage.CStr());
        return outcome;
    }
    GltfSceneDocument document = MoveTemp(loaded.value);
    RegisterAllMaterialTextures(*this, document);
    Utf8String libraryKey(path);
    Utf8String relativeKey{};
    if (GltfAssetPathResolver::TryMakeAssetsRelative(path, relativeKey)) {
        libraryKey = MoveTemp(relativeKey);
    }
    RegisterGltfMaterialsInLibrary(libraryKey.CStr(), document.materials, nullptr);
    gltfSceneCache.Add(key, document);
    EnsureInitialRetainCount(CachedAssetKind::GltfScene, key);
    ClearSyncLoadError(path);
    outcome.ok = true;
    outcome.value = document;
    return outcome;
}

bool GameWorldAssetCache::TryGetCachedGltfScene(const char* path, GltfSceneDocument& out) const {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    if (const GltfSceneDocument* cached = gltfSceneCache.Find(Utf8String(path))) {
        out = *cached;
        return true;
    }
    return false;
}

SkinnedGltfAsset GameWorldAssetCache::LoadSkinnedGltf(const char* path) {
    return TryLoadSkinnedGltf(path).value;
}

AssetLoadOutcome<SkinnedGltfAsset> GameWorldAssetCache::TryLoadSkinnedGltf(const char* path) {
    AssetLoadOutcome<SkinnedGltfAsset> outcome{};
    if (path != nullptr) {
        outcome.path = Utf8String(path);
    }
    if (path == nullptr || path[0] == '\0') {
        outcome.errorMessage = Utf8String("Empty skinned glTF path");
        return outcome;
    }
    const Utf8String key(path);
    if (const SkinnedGltfAsset* cached = skinnedGltfCache.Find(key)) {
        ClearSyncLoadError(path);
        outcome.ok = true;
        outcome.value = *cached;
        return outcome;
    }
    SkinnedMesh mesh;
    Skeleton skeleton;
    GltfMaterialDesc material{};
    Array<GltfMaterialDesc> materials;
    Array<Utf8String> materialVariantNames;
    std::uint32_t walkClip = 0;
    Quaternion bindUp{};
    float facingYaw = 0.0F;
    Utf8String loadError;
    if (!TryLoadSkinnedCharacterFromGltf(
                path,
                mesh,
                skeleton,
                nullptr,
                &material,
                &walkClip,
                &bindUp,
                &facingYaw,
                &materials,
                &materialVariantNames,
                &loadError)) {
        outcome.errorMessage = loadError.IsEmpty() ? Utf8String("Failed to load skinned glTF") : loadError;
        RecordSyncLoadError(path, outcome.errorMessage);
        std::fprintf(stderr, "Afire: LoadSkinnedGltf failed: %s\n", outcome.errorMessage.CStr());
        return outcome;
    }
    GltfSkinnedLoadValidator loadValidator;
    loadValidator.ValidateSkinnedLoad(skeleton, mesh, path);

    SkinnedGltfAsset asset{};
    asset.mesh = SharedPtr<SkinnedMesh>(new SkinnedMesh(MoveTemp(mesh)));
    asset.skeleton = SharedPtr<Skeleton>(new Skeleton(MoveTemp(skeleton)));
    asset.materials = materials;
    if (asset.materials.IsEmpty()) {
        asset.PrimaryMaterialMutable() = material;
    }
    asset.materialVariantNames = materialVariantNames;
    asset.walkClipIndex = walkClip;
    asset.bindUpAlignment = bindUp;
    asset.bindFacingYawOffset = facingYaw;
    RegisterAllMaterialTextures(*this, asset);
    RegisterGltfMaterialsInLibrary(
            path, asset.materials, asset.materials.IsEmpty() ? nullptr : &asset.materials[0]);
    skinnedGltfCache.Add(key, asset);
    EnsureInitialRetainCount(CachedAssetKind::SkinnedGltf, key);
    ClearSyncLoadError(path);
    outcome.ok = true;
    outcome.value = asset;
    return outcome;
}

void GameWorldAssetCache::RegisterSkinnedGltf(const SkinnedGltfAsset& asset, const char* cacheKey) {
    if (!asset.mesh || !asset.skeleton || cacheKey == nullptr || cacheKey[0] == '\0') {
        return;
    }
    SkinnedGltfAsset stored = asset;
    skinnedGltfCache.Add(Utf8String(cacheKey), stored);
    EnsureInitialRetainCount(CachedAssetKind::SkinnedGltf, Utf8String(cacheKey));
    RegisterAllMaterialTextures(*this, stored);
    RegisterGltfMaterialsInLibrary(
            cacheKey, stored.materials, stored.materials.IsEmpty() ? nullptr : &stored.materials[0]);
}

SharedPtr<Texture2D> GameWorldAssetCache::LoadTexture(const char* path) {
    return TryLoadTexture(path).value;
}

AssetLoadOutcome<SharedPtr<Texture2D>> GameWorldAssetCache::TryLoadTexture(const char* path) {
    AssetLoadOutcome<SharedPtr<Texture2D>> outcome{};
    if (path != nullptr) {
        outcome.path = Utf8String(path);
    }
    if (path == nullptr || path[0] == '\0') {
        outcome.errorMessage = Utf8String("Empty texture path");
        return outcome;
    }
    if (!IsRegularFile(path)) {
        outcome.errorMessage = Utf8String("Texture path is not a regular file: ");
        outcome.errorMessage.AppendUtf8(path);
        RecordSyncLoadError(path, outcome.errorMessage);
        return outcome;
    }
    const Utf8String key(path);
    if (const SharedPtr<Texture2D>* cached = textureCache.Find(key)) {
        ClearSyncLoadError(path);
        outcome.ok = true;
        outcome.value = *cached;
        return outcome;
    }
    auto tex = MakeShared<Texture2D>(Utf8String(path));
    if (!Texture2D::TryLoadFromFile(path, *tex)) {
        outcome.errorMessage = Utf8String("Failed to decode texture: ");
        outcome.errorMessage.AppendUtf8(path);
        RecordSyncLoadError(path, outcome.errorMessage);
        std::fprintf(stderr, "Afire: LoadTexture failed: %s\n", outcome.errorMessage.CStr());
        return outcome;
    }
    textureCache.Add(key, tex);
    EnsureInitialRetainCount(CachedAssetKind::Texture, key);
    ClearSyncLoadError(path);
    outcome.ok = true;
    outcome.value = tex;
    return outcome;
}

SharedPtr<Texture2D> GameWorldAssetCache::TryLoadTextureIfFileExists(const char* path) {
    if (!IsRegularFile(path)) {
        return SharedPtr<Texture2D>();
    }
    return TryLoadTexture(path).value;
}

SharedPtr<Mesh> GameWorldAssetCache::RegisterMesh(const SharedPtr<Mesh>& mesh, const char* cacheKey) {
    if (!mesh) {
        return SharedPtr<Mesh>();
    }
    if (cacheKey != nullptr && cacheKey[0] != '\0') {
        meshCache.Add(Utf8String(cacheKey), mesh);
        EnsureInitialRetainCount(CachedAssetKind::Mesh, Utf8String(cacheKey));
    }
    return mesh;
}

SharedPtr<Texture2D> GameWorldAssetCache::RegisterTexture(
        const SharedPtr<Texture2D>& texture,
        const char* cacheKey) {
    if (!texture) {
        return SharedPtr<Texture2D>();
    }
    if (cacheKey != nullptr && cacheKey[0] != '\0') {
        const Utf8String key(cacheKey);
        textureCache.Add(key, texture);
        textureKeyByPointer.Add(texture.Get(), key);
        const Utf8String& displayName = texture->GetName();
        if (!displayName.IsEmpty() && displayName != key) {
            textureCache.Add(displayName, texture);
        }
        EnsureInitialRetainCount(CachedAssetKind::Texture, key);
    }
    return texture;
}

SharedPtr<RenderTexture> GameWorldAssetCache::RegisterRenderTexture(
        const SharedPtr<RenderTexture>& texture,
        const char* cacheKey) {
    if (!texture) {
        return SharedPtr<RenderTexture>();
    }
    if (cacheKey != nullptr && cacheKey[0] != '\0') {
        renderTextureCache.Add(Utf8String(cacheKey), texture);
    }
    const Utf8String& displayName = texture->GetName();
    if (!displayName.IsEmpty()) {
        renderTextureCache.Add(displayName, texture);
    }
    return texture;
}

SharedPtr<RenderTexture> GameWorldAssetCache::TryGetRenderTextureByKey(const char* cacheKey) const {
    if (cacheKey == nullptr || cacheKey[0] == '\0') {
        return SharedPtr<RenderTexture>();
    }
    if (const SharedPtr<RenderTexture>* found = renderTextureCache.Find(Utf8String(cacheKey))) {
        return *found;
    }
    return SharedPtr<RenderTexture>();
}

SharedPtr<Mesh> GameWorldAssetCache::TryGetMeshByKeyOrPath(const char* keyOrPath) const {
    if (keyOrPath == nullptr || keyOrPath[0] == '\0') {
        return SharedPtr<Mesh>();
    }
    const Utf8String key(keyOrPath);
    if (const GltfAsset* g = gltfCache.Find(key)) {
        return g->mesh;
    }
    if (const SharedPtr<Mesh>* m = meshCache.Find(key)) {
        return *m;
    }
    return SharedPtr<Mesh>();
}

SharedPtr<Texture2D> GameWorldAssetCache::TryGetTextureByKeyOrPath(const char* keyOrPath) const {
    if (keyOrPath == nullptr || keyOrPath[0] == '\0') {
        return SharedPtr<Texture2D>();
    }
    const Utf8String key(keyOrPath);
    const SkinnedGltfAsset* sk = skinnedGltfCache.Find(key);
    const GltfAsset* gl = gltfCache.Find(key);
    if (sk != nullptr) {
        if (const SharedPtr<Texture2D> primary = sk->PrimaryBaseColor()) {
            return primary;
        }
    }
    if (gl != nullptr) {
        if (const SharedPtr<Texture2D> primary = gl->PrimaryBaseColor()) {
            return primary;
        }
    }
    if (const SharedPtr<Texture2D>* t = textureCache.Find(key)) {
        return *t;
    }
    return SharedPtr<Texture2D>();
}

Utf8String GameWorldAssetCache::TryFindTextureKey(const Texture2D* texture) const {
    if (texture == nullptr) {
        return {};
    }
    if (const Utf8String* key = textureKeyByPointer.Find(texture)) {
        return *key;
    }
    return texture->GetName();
}

bool GameWorldAssetCache::TryGetCachedGltf(const char* path, GltfAsset& out) const {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    if (const GltfAsset* g = gltfCache.Find(Utf8String(path))) {
        out = *g;
        return static_cast<bool>(out.mesh);
    }
    return false;
}

bool GameWorldAssetCache::TryGetCachedSkinnedGltf(const char* path, SkinnedGltfAsset& out) const {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }
    if (const SkinnedGltfAsset* s = skinnedGltfCache.Find(Utf8String(path))) {
        out = *s;
        return static_cast<bool>(out.mesh && out.skeleton);
    }
    return false;
}

bool GameWorldAssetCache::TryGetAxisAlignedBoundsForKeyOrPath(
        const char* keyOrPath,
        Vector3& outMin,
        Vector3& outMax) const {
    if (keyOrPath == nullptr || keyOrPath[0] == '\0') {
        return false;
    }
    const Utf8String key(keyOrPath);
    if (const GltfAsset* g = gltfCache.Find(key)) {
        if (g->mesh && g->mesh->TryComputeAxisAlignedBounds(outMin, outMax)) {
            return true;
        }
    }
    if (const SharedPtr<Mesh>* m = meshCache.Find(key)) {
        if (*m && (*m)->TryComputeAxisAlignedBounds(outMin, outMax)) {
            return true;
        }
    }
    if (const SkinnedGltfAsset* sk = skinnedGltfCache.Find(key)) {
        if (!sk->mesh) {
            return false;
        }
        const Array<SkinnedMesh::Vertex>& sv = sk->mesh->GetVertices();
        if (sv.IsEmpty()) {
            return false;
        }
        outMin = sv[0].position;
        outMax = sv[0].position;
        for (std::size_t vi = 1; vi < sv.GetSize(); ++vi) {
            const Vector3& p = sv[vi].position;
            outMin.x = std::min(outMin.x, p.x);
            outMin.y = std::min(outMin.y, p.y);
            outMin.z = std::min(outMin.z, p.z);
            outMax.x = std::max(outMax.x, p.x);
            outMax.y = std::max(outMax.y, p.y);
            outMax.z = std::max(outMax.z, p.z);
        }
        return true;
    }
    return false;
}

MaterialAsset GameWorldAssetCache::LoadMaterial(const char* path) {
    return TryLoadMaterial(path).value;
}

AssetLoadOutcome<MaterialAsset> GameWorldAssetCache::TryLoadMaterial(const char* path) {
    AssetLoadOutcome<MaterialAsset> outcome{};
    if (path != nullptr) {
        outcome.path = Utf8String(path);
    }
    if (path == nullptr || path[0] == '\0') {
        outcome.errorMessage = Utf8String("Empty material path");
        return outcome;
    }
    const Utf8String key(path);
    if (const MaterialAsset* cached = materialCache.Find(key)) {
        ClearSyncLoadError(path);
        outcome.ok = true;
        outcome.value = *cached;
        return outcome;
    }
    outcome = MaterialAssetLoader::TryLoadFromFile(path, *this);
    if (outcome.ok) {
        materialCache.Add(key, outcome.value);
        EnsureInitialRetainCount(CachedAssetKind::Material, key);
        ClearSyncLoadError(path);
    } else {
        if (outcome.errorMessage.IsEmpty()) {
            outcome.errorMessage = Utf8String("Failed to load material asset");
            std::fprintf(stderr, "Afire: LoadMaterial failed: %s\n", path);
        }
        RecordSyncLoadError(path, outcome.errorMessage);
    }
    return outcome;
}

void GameWorldAssetCache::RegisterMaterial(const MaterialAsset& material, const char* cacheKey) {
    if (cacheKey == nullptr || cacheKey[0] == '\0') {
        return;
    }
    materialCache.Add(Utf8String(cacheKey), material);
    EnsureInitialRetainCount(CachedAssetKind::Material, Utf8String(cacheKey));
    RegisterMaterialTextures(*this, material);
}

const MaterialAsset* GameWorldAssetCache::TryGetMaterialByKeyOrPath(const char* keyOrPath) const {
    if (keyOrPath == nullptr || keyOrPath[0] == '\0') {
        return nullptr;
    }
    return materialCache.Find(Utf8String(keyOrPath));
}

VfxAsset GameWorldAssetCache::LoadVfx(const char* path) {
    return TryLoadVfx(path).value;
}

AssetLoadOutcome<VfxAsset> GameWorldAssetCache::TryLoadVfx(const char* path) {
    AssetLoadOutcome<VfxAsset> outcome{};
    if (path != nullptr) {
        outcome.path = Utf8String(path);
    }
    if (path == nullptr || path[0] == '\0') {
        outcome.errorMessage = Utf8String("Empty VFX path");
        return outcome;
    }
    const Utf8String key(path);
    if (const VfxAsset* cached = vfxCache.Find(key)) {
        ClearSyncLoadError(path);
        outcome.ok = true;
        outcome.value = *cached;
        return outcome;
    }
    outcome = VfxAssetLoader::TryLoadFromFile(path, *this);
    if (outcome.ok) {
        vfxCache.Add(key, outcome.value);
        ClearSyncLoadError(path);
    } else {
        if (outcome.errorMessage.IsEmpty()) {
            outcome.errorMessage = Utf8String("Failed to load VFX asset");
            std::fprintf(stderr, "Afire: LoadVfx failed: %s\n", path);
        }
        RecordSyncLoadError(path, outcome.errorMessage);
    }
    return outcome;
}

void GameWorldAssetCache::RegisterVfx(const VfxAsset& asset, const char* cacheKey) {
    if (cacheKey == nullptr || cacheKey[0] == '\0') {
        return;
    }
    vfxCache.Add(Utf8String(cacheKey), asset);
}

const VfxAsset* GameWorldAssetCache::TryGetVfxByKeyOrPath(const char* keyOrPath) const {
    if (keyOrPath == nullptr || keyOrPath[0] == '\0') {
        return nullptr;
    }
    if (const VfxAsset* cached = vfxCache.Find(Utf8String(keyOrPath))) {
        return cached;
    }
    const Utf8String resolved = VfxAssetLoader::ResolveReadablePath(keyOrPath);
    if (resolved.IsEmpty()) {
        return nullptr;
    }
    return vfxCache.Find(resolved);
}

void GameWorldAssetCache::BumpRetainCount(const CachedAssetKind kind, const Utf8String& key) {
    HashMap<Utf8String, std::uint32_t, Detail::Utf8StringHasher>* map = nullptr;
    switch (kind) {
        case CachedAssetKind::Mesh:
            map = &meshRetainCounts;
            break;
        case CachedAssetKind::Texture:
            map = &textureRetainCounts;
            break;
        case CachedAssetKind::Material:
            map = &materialRetainCounts;
            break;
        case CachedAssetKind::Gltf:
            map = &gltfRetainCounts;
            break;
        case CachedAssetKind::GltfScene:
            map = &gltfSceneRetainCounts;
            break;
        case CachedAssetKind::SkinnedGltf:
            map = &skinnedGltfRetainCounts;
            break;
    }
    if (map == nullptr) {
        return;
    }
    if (std::uint32_t* count = map->Find(key)) {
        ++(*count);
    } else {
        map->Add(key, 1U);
    }
}

void GameWorldAssetCache::EnsureInitialRetainCount(const CachedAssetKind kind, const Utf8String& key) {
    HashMap<Utf8String, std::uint32_t, Detail::Utf8StringHasher>* map = nullptr;
    switch (kind) {
        case CachedAssetKind::Mesh:
            map = &meshRetainCounts;
            break;
        case CachedAssetKind::Texture:
            map = &textureRetainCounts;
            break;
        case CachedAssetKind::Material:
            map = &materialRetainCounts;
            break;
        case CachedAssetKind::Gltf:
            map = &gltfRetainCounts;
            break;
        case CachedAssetKind::GltfScene:
            map = &gltfSceneRetainCounts;
            break;
        case CachedAssetKind::SkinnedGltf:
            map = &skinnedGltfRetainCounts;
            break;
    }
    if (map != nullptr && map->Find(key) == nullptr) {
        map->Add(key, 1U);
    }
}

std::uint32_t GameWorldAssetCache::GetRetainCount(const CachedAssetKind kind, const Utf8String& key) const {
    const HashMap<Utf8String, std::uint32_t, Detail::Utf8StringHasher>* map = nullptr;
    switch (kind) {
        case CachedAssetKind::Mesh:
            map = &meshRetainCounts;
            break;
        case CachedAssetKind::Texture:
            map = &textureRetainCounts;
            break;
        case CachedAssetKind::Material:
            map = &materialRetainCounts;
            break;
        case CachedAssetKind::Gltf:
            map = &gltfRetainCounts;
            break;
        case CachedAssetKind::GltfScene:
            map = &gltfSceneRetainCounts;
            break;
        case CachedAssetKind::SkinnedGltf:
            map = &skinnedGltfRetainCounts;
            break;
    }
    if (map == nullptr) {
        return 0U;
    }
    if (const std::uint32_t* count = map->Find(key)) {
        return *count;
    }
    return 0U;
}

bool GameWorldAssetCache::EvictIfUnretained(const CachedAssetKind kind, const Utf8String& key) {
    if (GetRetainCount(kind, key) != 0U) {
        return false;
    }
    switch (kind) {
        case CachedAssetKind::Mesh:
            meshCache.Remove(key);
            break;
        case CachedAssetKind::Texture:
            if (const SharedPtr<Texture2D>* tex = textureCache.Find(key)) {
                const Utf8String displayName = (*tex)->GetName();
                if (!displayName.IsEmpty() && displayName != key) {
                    textureCache.Remove(displayName);
                }
                textureKeyByPointer.Remove(tex->Get());
            }
            textureCache.Remove(key);
            break;
        case CachedAssetKind::Material:
            materialCache.Remove(key);
            break;
        case CachedAssetKind::Gltf:
            gltfCache.Remove(key);
            break;
        case CachedAssetKind::GltfScene:
            gltfSceneCache.Remove(key);
            break;
        case CachedAssetKind::SkinnedGltf:
            skinnedGltfCache.Remove(key);
            break;
    }
    if (HashMap<Utf8String, std::uint32_t, Detail::Utf8StringHasher>* map = [&]() -> HashMap<Utf8String, std::uint32_t, Detail::Utf8StringHasher>* {
        switch (kind) {
            case CachedAssetKind::Mesh:
                return &meshRetainCounts;
            case CachedAssetKind::Texture:
                return &textureRetainCounts;
            case CachedAssetKind::Material:
                return &materialRetainCounts;
            case CachedAssetKind::Gltf:
                return &gltfRetainCounts;
            case CachedAssetKind::GltfScene:
                return &gltfSceneRetainCounts;
            case CachedAssetKind::SkinnedGltf:
                return &skinnedGltfRetainCounts;
        }
        return nullptr;
    }()) {
        map->Remove(key);
    }
    return true;
}

void GameWorldAssetCache::RetainAsset(const CachedAssetKind kind, const char* key) {
    if (key == nullptr || key[0] == '\0') {
        return;
    }
    BumpRetainCount(kind, Utf8String(key));
}

bool GameWorldAssetCache::ReleaseAsset(const CachedAssetKind kind, const char* key) {
    if (key == nullptr || key[0] == '\0') {
        return false;
    }
    const Utf8String cacheKey(key);
    HashMap<Utf8String, std::uint32_t, Detail::Utf8StringHasher>* map = nullptr;
    switch (kind) {
        case CachedAssetKind::Mesh:
            map = &meshRetainCounts;
            break;
        case CachedAssetKind::Texture:
            map = &textureRetainCounts;
            break;
        case CachedAssetKind::Material:
            map = &materialRetainCounts;
            break;
        case CachedAssetKind::Gltf:
            map = &gltfRetainCounts;
            break;
        case CachedAssetKind::GltfScene:
            map = &gltfSceneRetainCounts;
            break;
        case CachedAssetKind::SkinnedGltf:
            map = &skinnedGltfRetainCounts;
            break;
    }
    if (map == nullptr) {
        return false;
    }
    if (std::uint32_t* count = map->Find(cacheKey)) {
        if (*count > 0U) {
            --(*count);
        }
        if (*count == 0U) {
            return EvictIfUnretained(kind, cacheKey);
        }
    }
    return false;
}

std::uint32_t GameWorldAssetCache::GetAssetRetainCount(const CachedAssetKind kind, const char* key) const {
    if (key == nullptr || key[0] == '\0') {
        return 0U;
    }
    return GetRetainCount(kind, Utf8String(key));
}

bool GameWorldAssetCache::TryAutoPackTextureIntoAtlas(
        const char* atlasGroupKey,
        const SharedPtr<Texture2D>& texture) {
    if (atlasGroupKey == nullptr || atlasGroupKey[0] == '\0' || !texture || texture->HasAtlasBinding()) {
        return false;
    }
    if (texture->GetWidth() > 512U || texture->GetHeight() > 512U) {
        return false;
    }
    if (!autoPackAtlasBuilder) {
        autoPackAtlasBuilder = MakeUnique<SceneTextureAtlas>();
    }
    if (!autoPackAtlasBuilder->TryAdd(texture)) {
        Utf8String atlasName = Utf8String("atlas/");
        atlasName.AppendUtf8(atlasGroupKey);
        if (SharedPtr<Texture2D> atlas = autoPackAtlasBuilder->Finalize(atlasName)) {
            RegisterTexture(atlas, atlasName.CStr());
            finalizedAtlases.Add(Utf8String(atlasGroupKey), atlas);
        }
        autoPackAtlasBuilder = MakeUnique<SceneTextureAtlas>();
        if (!autoPackAtlasBuilder->TryAdd(texture)) {
            return false;
        }
    }
    return true;
}

void GameWorldAssetCache::FinalizePendingAutoPackAtlas(const char* atlasGroupKey) {
    if (atlasGroupKey == nullptr || atlasGroupKey[0] == '\0') {
        return;
    }
    if (!autoPackAtlasBuilder || autoPackAtlasBuilder->IsEmpty()) {
        return;
    }
    Utf8String atlasName = Utf8String("atlas/");
    atlasName.AppendUtf8(atlasGroupKey);
    if (SharedPtr<Texture2D> atlas = autoPackAtlasBuilder->Finalize(atlasName)) {
        RegisterTexture(atlas, atlasName.CStr());
        finalizedAtlases.Add(Utf8String(atlasGroupKey), atlas);
    }
    autoPackAtlasBuilder.Reset();
}

bool GameWorldAssetCache::BuildTextureAtlas(
        const char* atlasKey,
        const char* const* textureKeys,
        const std::size_t count) {
    if (atlasKey == nullptr || atlasKey[0] == '\0' || textureKeys == nullptr || count == 0U) {
        return false;
    }
    SceneTextureAtlas builder{};
    for (std::size_t i = 0; i < count; ++i) {
        const char* textureKey = textureKeys[i];
        if (textureKey == nullptr || textureKey[0] == '\0') {
            continue;
        }
        SharedPtr<Texture2D> tex = TryGetTextureByKeyOrPath(textureKey);
        if (!tex) {
            tex = LoadTexture(textureKey);
        }
        if (!tex) {
            continue;
        }
        (void)builder.TryAdd(tex);
    }
    if (builder.IsEmpty()) {
        return false;
    }
    Utf8String atlasName = Utf8String("atlas/");
    atlasName.AppendUtf8(atlasKey);
    SharedPtr<Texture2D> atlas = builder.Finalize(atlasName);
    if (!atlas) {
        return false;
    }
    RegisterTexture(atlas, atlasKey);
    finalizedAtlases.Add(Utf8String(atlasKey), atlas);
    return true;
}

}  // namespace Afire
