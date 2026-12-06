#pragma once

#include <cstddef>

namespace Spark {

/** Progress for an in-flight <c>SceneManager</c> load (0 = started, 1 = ready). */
struct SceneLoadProgress {
    /** Deferred components still waiting on assets or handlers. */
    std::size_t pendingComponents = 0;
    /** Outstanding asset loader jobs (queued + decoding). */
    std::size_t outstandingAssetJobs = 0;
    /** Heuristic 0..1; reaches 1 when <c>IsSceneReady</c> is true. */
    float normalized = 0.0F;
    bool ready = false;
    bool failed = false;
};

}  // namespace Spark