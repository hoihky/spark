#include "afire/gameplay/AfireGameplayModule.hpp"

#include "afire/scene/serialization/ComponentSnapshotHandlersGameplay.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"

namespace Afire {

void RegisterAfireGameplaySnapshotHandlers(ComponentSnapshotRegistry& registry) {
    // Prefer RegisterAllBuiltInSnapshotHandlers for a full registry. This entry registers
    // only the gameplay/FPS handler set onto a custom or incremental registry.
    RegisterGameplaySnapshotHandlers(registry);
}

}  // namespace Afire
