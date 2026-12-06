#pragma once

#include "spark/core/Utf8String.hpp"
#include "spark/scene/level/LevelTransitionSpec.hpp"

namespace Spark {

class GameObject;

/** Portal from <c>LevelPortalComponent</c> or legacy entity name: <c>Portal|scenes/map.sparkscene|Player</c>. */
class LevelPortal final {
public:
    [[nodiscard]] bool IsValid() const noexcept { return valid; }
    [[nodiscard]] const Utf8String& GetScenePath() const noexcept { return scenePath; }
    [[nodiscard]] const Utf8String& GetSpawnName() const noexcept { return spawnName; }

    [[nodiscard]] LevelTransitionSpec MakeTransitionSpec() const noexcept;

    /** Returns invalid portal when <paramref name="objectName"/> is not a portal. */
    [[nodiscard]] static LevelPortal ParseObjectName(const char* objectName) noexcept;

    /** Component-first; falls back to <c>ParseObjectName</c> on the owner name. */
    [[nodiscard]] static LevelPortal TryResolve(const GameObject& object) noexcept;

private:
    bool valid = false;
    Utf8String scenePath{};
    Utf8String spawnName{"Player"};
};

}  // namespace Spark