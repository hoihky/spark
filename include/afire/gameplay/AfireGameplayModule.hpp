#pragma once

namespace Afire {

class ComponentSnapshotRegistry;
class GameWorld;

/** Registers gameplay/game-flow snapshot handlers (call once at startup). */
void RegisterAfireGameplaySnapshotHandlers(ComponentSnapshotRegistry& registry);

}  // namespace Afire
