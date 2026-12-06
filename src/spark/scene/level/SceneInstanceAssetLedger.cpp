#include "spark/scene/level/SceneInstanceAssetLedger.hpp"

#include "spark/scene/core/GameWorld.hpp"
#include "spark/scene/core/world/WorldAssets.hpp"

#include <cstring>

namespace Spark {

namespace {

bool ParseMeshAssetPath(const char* payload, char* outAsset, const std::size_t cap) noexcept {
    if (payload == nullptr || outAsset == nullptr || cap == 0) {
        return false;
    }
    char slotTag[32]{};
    if (std::sscanf(payload, "%31s", slotTag) != 1) {
        return false;
    }
    const char* cursor = payload;
    while (*cursor != '\0' && *cursor != ' ') {
        ++cursor;
    }
    while (*cursor == ' ') {
        ++cursor;
    }
    if (*cursor != '"') {
        return false;
    }
    ++cursor;
    std::size_t n = 0;
    while (*cursor != '\0' && *cursor != '"' && n + 1 < cap) {
        outAsset[n++] = *cursor++;
    }
    outAsset[n] = '\0';
    return n > 0 && std::strcmp(outAsset, "builtin:unit_cube") != 0;
}

Utf8String JoinRoot(const char* assetsRoot, const char* relative) {
    Utf8String full(assetsRoot != nullptr ? assetsRoot : "");
    if (!full.IsEmpty() && full.CStr()[full.ByteLength() - 1] != '/') {
        full.AppendUtf8("/");
    }
    if (relative != nullptr) {
        full.AppendUtf8(relative);
    }
    return full;
}

}  // namespace

SceneInstanceAssetLedger::InstanceRecord* SceneInstanceAssetLedger::FindRecord(const SceneInstanceId id) noexcept {
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        if (instances[i].id == id) {
            return &instances[i];
        }
    }
    return nullptr;
}

void SceneInstanceAssetLedger::RetainKey(
        const SceneInstanceId id,
        const CachedAssetKind kind,
        const Utf8String& key) noexcept {
    if (id == kInvalidSceneInstanceId || key.IsEmpty()) {
        return;
    }
    InstanceRecord* record = FindRecord(id);
    if (record == nullptr) {
        InstanceRecord created{};
        created.id = id;
        instances.PushBack(MoveTemp(created));
        record = &instances[instances.GetSize() - 1];
    }
    for (std::size_t i = 0; i < record->keys.GetSize(); ++i) {
        if (record->keys[i].kind == kind && record->keys[i].key == key) {
            return;
        }
    }
    RetainedKey entry{};
    entry.kind = kind;
    entry.key = key;
    record->keys.PushBack(MoveTemp(entry));
}

void SceneInstanceAssetLedger::OnInstanceLoaded(
        GameWorld& world,
        const SceneInstanceId id,
        const SceneDocument& document,
        const char* assetsRoot) noexcept {
    (void)world;
    const char* root = assetsRoot;
    if (root == nullptr || root[0] == '\0') {
        root = document.header.assetsRoot.IsEmpty() ? nullptr : document.header.assetsRoot.CStr();
    }
    if (root == nullptr) {
        return;
    }
    for (std::size_t ei = 0; ei < document.entities.GetSize(); ++ei) {
        const EntityRecord& entity = document.entities[ei];
        for (std::size_t ci = 0; ci < entity.components.GetSize(); ++ci) {
            const ComponentRecord& component = entity.components[ci];
            if (std::strcmp(component.kind.CStr(), "mesh") != 0) {
                continue;
            }
            char asset[384]{};
            if (!ParseMeshAssetPath(component.payload.CStr(), asset, sizeof(asset))) {
                continue;
            }
            const Utf8String full = JoinRoot(root, asset);
            RetainKey(id, CachedAssetKind::Gltf, full);
            world.Assets().RetainAsset(CachedAssetKind::Gltf, full.CStr());
        }
    }
}

void SceneInstanceAssetLedger::ReleaseInstance(GameWorld& world, const SceneInstanceId id) noexcept {
    InstanceRecord* record = FindRecord(id);
    if (record == nullptr) {
        return;
    }
    for (std::size_t i = 0; i < record->keys.GetSize(); ++i) {
        const RetainedKey& key = record->keys[i];
        world.Assets().ReleaseAsset(key.kind, key.key.CStr());
    }
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        if (instances[i].id == id) {
            instances.RemoveAt(i);
            break;
        }
    }
}

void SceneInstanceAssetLedger::ClearAll(GameWorld& world) noexcept {
    while (!instances.IsEmpty()) {
        ReleaseInstance(world, instances[0].id);
    }
}

}  // namespace Spark