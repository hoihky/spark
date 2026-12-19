#pragma once

#include "afire/core/SharedPtr.hpp"
#include "afire/scene/submit/detail/SceneSubmitDetail.hpp"
#include "afire/scene/tilemap/TilemapGridCoordinates.hpp"

namespace Afire {

class GameWorld;
class Texture2D;
struct SceneRenderParams;

/** Builds a tilemap-aligned fog quad for the world sprite pass. */
class FogOfWarScreenPresenter final {
public:
    void AppendWorldSprite(
            SceneRenderParams& params,
            GameWorld& world,
            const SharedPtr<Texture2D>& fogMaskTexture,
            const TilemapGridFrame& frame,
            const SceneSubmitDetail::FindSceneTextureFn& findSceneTexture) const noexcept;
};

}  // namespace Afire
