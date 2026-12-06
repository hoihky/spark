#include "spark/scene/level/LevelPortal.hpp"

#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/world/LevelPortalComponent.hpp"

#include <algorithm>
#include <cstring>

namespace Spark {

LevelTransitionSpec LevelPortal::MakeTransitionSpec() const noexcept {
    if (!valid) {
        return {};
    }
    LevelTransitionSpec spec = LevelTransitionSpec::FromSceneAssetPath(scenePath);
    spec.spawnPointName = spawnName;
    return spec;
}

LevelPortal LevelPortal::ParseObjectName(const char* objectName) noexcept {
    LevelPortal out{};
    if (objectName == nullptr || objectName[0] == '\0') {
        return out;
    }
    if (std::strncmp(objectName, "Portal|", 7) != 0) {
        return out;
    }
    const char* cursor = objectName + 7;
    const char* pathEnd = std::strchr(cursor, '|');
    if (pathEnd == nullptr || pathEnd == cursor) {
        return out;
    }
    char pathBuf[512]{};
    const std::size_t pathLen = static_cast<std::size_t>(pathEnd - cursor);
    const std::size_t copyLen = std::min(pathLen, sizeof(pathBuf) - 1);
    std::memcpy(pathBuf, cursor, copyLen);
    pathBuf[copyLen] = '\0';
    out.scenePath = Utf8String(pathBuf);
    const char* spawn = pathEnd + 1;
    if (spawn[0] != '\0') {
        out.spawnName = Utf8String(spawn);
    }
    out.valid = !out.scenePath.IsEmpty();
    return out;
}

LevelPortal LevelPortal::TryResolve(const GameObject& object) noexcept {
    if (const auto* portalComponent = object.GetComponent<LevelPortalComponent>()) {
        if (!portalComponent->IsEnabled()) {
            return {};
        }
        LevelPortal out{};
        out.scenePath = portalComponent->GetDestinationScenePath();
        out.spawnName = portalComponent->GetSpawnName();
        out.valid = !out.scenePath.IsEmpty();
        return out;
    }
    return ParseObjectName(object.GetName().CStr());
}

}  // namespace Spark