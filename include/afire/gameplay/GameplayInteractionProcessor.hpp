#pragma once

#include "afire/gameplay/GameplayInteractionQuery.hpp"

namespace Afire {

class GameObject;
class GameWorld;

/** Dispatches interact input to the nearest interactable (2D or 3D distance). */
class GameplayInteractionProcessor final {
public:
    [[nodiscard]] bool ProcessInteractPress(GameWorld& world, GameObject& instigator) noexcept;

private:
    GameplayInteractionQuery query{};
};

}  // namespace Afire
