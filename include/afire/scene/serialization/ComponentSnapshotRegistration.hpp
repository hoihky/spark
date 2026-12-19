#pragma once

namespace Afire {

class ComponentSnapshotRegistry;

/**
 * Single entry point that registers every built-in <c>IComponentSnapshotHandler</c>
 * (core, rendering, tilemap, physics, UI, gameplay, game-flow).
 * <c>ComponentSnapshotRegistry::Default()</c> calls this once.
 *
 * Prefer this over calling individual <c>Register*SnapshotHandlers</c> helpers unless you
 * intentionally build a trimmed registry (e.g. tests). Gameplay-only subset:
 * <c>RegisterGameplaySnapshotHandlers</c> / <c>RegisterAfireGameplaySnapshotHandlers</c>.
 */
void RegisterAllBuiltInSnapshotHandlers(ComponentSnapshotRegistry& registry);

}  // namespace Afire
