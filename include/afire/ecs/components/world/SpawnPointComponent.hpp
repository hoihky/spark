#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameComponent.hpp"

namespace Afire {

/**
 * Named spawn location for scene transitions and play-in-editor.
 * Optional default prefab path is relative to the scene/assets root.
 */
class SpawnPointComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::SpawnPoint;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] const Utf8String& GetSpawnName() const noexcept { return spawnName; }
    [[nodiscard]] const Utf8String& GetDefaultPrefabPath() const noexcept { return defaultPrefabPath; }

    void SetSpawnName(const char* name) noexcept { spawnName = Utf8String(name != nullptr ? name : ""); }
    void SetDefaultPrefabPath(const char* path) noexcept {
        defaultPrefabPath = Utf8String(path != nullptr ? path : "");
    }

private:
    Utf8String spawnName{"Player"};
    Utf8String defaultPrefabPath{};
};

}  // namespace Afire
