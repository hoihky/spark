#include "spark/gameplay/SparkGameplayModule.hpp"

#include "spark/scene/serialization/ComponentSnapshotHandlersGameplay.hpp"
#include "spark/scene/serialization/ComponentSnapshotRegistry.hpp"

namespace Spark {

void RegisterSparkGameplaySnapshotHandlers(ComponentSnapshotRegistry& registry) {
    // Prefer RegisterAllBuiltInSnapshotHandlers for a full registry. This entry registers
    // only the gameplay/FPS handler set onto a custom or incremental registry.
    RegisterGameplaySnapshotHandlers(registry);
}

}  // namespace Spark
