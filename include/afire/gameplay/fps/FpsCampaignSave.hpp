#pragma once

#include "afire/core/Utf8String.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector3.hpp"

namespace Afire {

/** Checkpoint persistence for the FPS campaign demo. */
class FpsCampaignSave final {
public:
    Utf8String mapPath{"scenes/fps_outdoor.afirescene"};
    Utf8String spawnName{"Player"};
    Vector3 feetPosition{Vector3::Zero};
    Quaternion feetRotation = Quaternion::Identity;
    int ammoInMag = 24;
    int ammoReserve = 96;

    [[nodiscard]] static Utf8String DefaultPath() noexcept;
    [[nodiscard]] bool TryLoadFromDisk() noexcept;
    [[nodiscard]] bool TrySaveToDisk() const noexcept;
};

}  // namespace Afire