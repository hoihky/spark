#pragma once

#include "afire/scene/tilemap/TileCell.hpp"
#include "afire/scene/tilemap/TileDefinition.hpp"
#include "afire/scene/tilemap/TilemapGameplayWalkRule.hpp"

namespace Afire {

/** Evaluates walkability / path-blocking from tile metadata and walk rules. */
class TilemapGameplayRuleEvaluator final {
public:
    [[nodiscard]] bool BlocksGameplayPath(
            const TileCell& cell,
            const TileDefinition& definition,
            TilemapGameplayWalkRule rule) const noexcept;
};

}  // namespace Afire
