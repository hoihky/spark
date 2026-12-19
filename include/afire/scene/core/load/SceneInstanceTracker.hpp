#pragma once

#include "afire/core/Array.hpp"
#include "afire/scene/core/load/SceneInstanceId.hpp"

namespace Afire {

class SceneManager;

/** Tracks additive scene instances loaded into one world (Registry of instance ids). */
class SceneInstanceTracker final {
public:
    void Register(SceneInstanceId instanceId) noexcept;
    void UnloadAll(SceneManager& manager) noexcept;
    void Clear() noexcept;

    [[nodiscard]] bool Contains(SceneInstanceId instanceId) const noexcept;
    [[nodiscard]] std::size_t GetCount() const noexcept { return instanceIds.GetSize(); }

private:
    Array<SceneInstanceId> instanceIds{};
};

}  // namespace Afire
