#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/scene/assets/CachedAssetKind.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"

namespace Afire {

class GameWorld;

/** Retains GPU/cache keys while a scene instance is loaded; releases them on unload. */
class SceneInstanceAssetLedger final {
public:
    void OnInstanceLoaded(
            GameWorld& world,
            const SceneInstanceId id,
            const SceneDocument& document,
            const char* assetsRoot) noexcept;
    void ReleaseInstance(GameWorld& world, const SceneInstanceId id) noexcept;
    void ClearAll(GameWorld& world) noexcept;

private:
    struct RetainedKey {
        CachedAssetKind kind = CachedAssetKind::Gltf;
        Utf8String key{};
    };

    struct InstanceRecord {
        SceneInstanceId id = kInvalidSceneInstanceId;
        Array<RetainedKey> keys{};
    };

    void RetainKey(const SceneInstanceId id, CachedAssetKind kind, const Utf8String& key) noexcept;
    [[nodiscard]] InstanceRecord* FindRecord(const SceneInstanceId id) noexcept;

    Array<InstanceRecord> instances{};
};

}  // namespace Afire