#pragma once

#include "afire/ecs/GameComponent.hpp"
#include "afire/gameplay/fog/FogOfWarExplorationMap.hpp"
#include "afire/gameplay/fog/FogOfWarMaskTextureBuilder.hpp"
#include "afire/gameplay/fog/FogOfWarScreenPresenter.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/submit/detail/SceneSubmitDetail.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/scene/tilemap/TilemapGridCoordinates.hpp"

namespace Afire {

class GameObject;
class GameWorld;
class TilemapGameplayGridComponent;
struct SceneRenderParams;

/** Tilemap-aligned fog-of-war exploration and mask presentation. */
class FogOfWar2DComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::FogOfWar2D;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    void OnAttach(GameObject& owner) override;

    void SetVisionRadiusWorld(const float radius) noexcept { visionRadiusWorld = radius; }
    [[nodiscard]] float GetVisionRadiusWorld() const noexcept { return visionRadiusWorld; }

    void SetRevealTarget(GameObject* target) noexcept { revealTarget = target; }
    [[nodiscard]] GameObject* GetRevealTarget() const noexcept { return revealTarget; }

    [[nodiscard]] const SharedPtr<Texture2D>& GetMaskTexture() const noexcept { return maskTexture; }
    [[nodiscard]] const FogOfWarExplorationMap& GetExplorationMap() const noexcept { return exploration; }

    void SyncGridFromOwner(GameObject& owner) noexcept;
    void RevealAtWorldPosition(const Vector2& worldXY, const TilemapGridFrame& frame) noexcept;
    void RebuildMaskTexture() noexcept;

    void SubmitSceneDraw(
            SceneRenderParams& params,
            GameWorld& world,
            const TilemapGridFrame& frame,
            const SceneSubmitDetail::FindSceneTextureFn& findSceneTexture) const noexcept;

private:
    FogOfWarExplorationMap exploration{};
    FogOfWarMaskTextureBuilder maskBuilder{};
    FogOfWarScreenPresenter screenPresenter{};
    SharedPtr<Texture2D> maskTexture{};
    GameObject* revealTarget = nullptr;
    float visionRadiusWorld = 5.5F;
    bool gridSynced = false;
};

}  // namespace Afire
