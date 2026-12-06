#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/scene/assets/CachedAssetKind.hpp"
#include "spark/scene/core/load/SceneInstanceId.hpp"
#include "spark/scene/serialization/SceneDocument.hpp"

namespace Spark {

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

}  // namespace Spark