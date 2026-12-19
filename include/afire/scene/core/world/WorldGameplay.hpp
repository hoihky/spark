#pragma once

#include "afire/scene/core/world/WorldView.hpp"

namespace Afire {

class GameObject;

/** Gameplay interaction and post-physics hooks bound to one world. */
class WorldGameplay final : public WorldView {
public:
    using WorldView::WorldView;

#if AFIRE_HAS_GAMEPLAY
    void AfterPhysics2D() noexcept;
    [[nodiscard]] bool InteractPress(GameObject& instigator) noexcept;
    void InteractIfPressed2D(GameObject& instigator, bool pressed) noexcept;
#else
    void AfterPhysics2D() noexcept {}
    [[nodiscard]] bool InteractPress(GameObject&) noexcept { return false; }
    void InteractIfPressed2D(GameObject&, bool) noexcept {}
#endif
};

}  // namespace Afire
