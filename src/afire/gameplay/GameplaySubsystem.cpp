#include "afire/gameplay/GameplaySubsystem.hpp"

#include "afire/gameplay/GameplayInteractionProcessor.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace Afire {

namespace {

GameplayInteractionProcessor& GetSharedInteractProcessor() noexcept {
    static GameplayInteractionProcessor processor{};
    return processor;
}

}  // namespace

void GameplaySubsystem::AfterPhysics2D(GameWorld& world) noexcept {
    world.FlushPendingDestroyGameObjects();
}

bool GameplaySubsystem::ProcessInteractPress(GameWorld& world, GameObject& instigator) noexcept {
    return GetSharedInteractProcessor().ProcessInteractPress(world, instigator);
}

}  // namespace Afire
