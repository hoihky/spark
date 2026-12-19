#pragma once

#include "afire/core/Array.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/render/scene/SceneBlendMode.hpp"
#include "afire/scene/submit/SceneSpriteTileCull.hpp"
#include "afire/core/Function.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace Afire {

class GameWorld;
class TilemapComponent;  // FillAtlasFields

/**
 * Walks ECS tilemaps and fills <c>SceneRenderParams::tilemaps</c> plus the shared
 * <c>tilemapTiles</c> pool with view-culled tile instances.
 */
class SceneTilemapSubmit {
public:
    using FindTextureLayerFn = Function<std::int32_t(const SharedPtr<Texture2D>&)>;
    using ResolveBlendModeFn = Function<SceneBlendMode(const GameObject&)>;

    void Submit(
            GameWorld& world,
            SceneRenderParams& params,
            const SceneSpriteTileCull& cull,
            const FindTextureLayerFn& findTextureLayer,
            const ResolveBlendModeFn& resolveBlendMode) const noexcept;

private:
    static void FillAtlasFields(const TilemapComponent& tilemap, SceneTilemapDraw& draw) noexcept;
};

}  // namespace Afire
