#pragma once

#include "afire/demo/DemoFoundation.hpp"
#include "afire/ecs/components/camera/Camera2DComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/texture/Texture2D.hpp"

namespace Afire::Platformer2D {

/**
 * Screen-anchored health bar built from world sprites parented to the camera each frame.
 * Observes health values and maps them to a fill width (progress-bar / "blood meter" pattern).
 */
class HealthHud final {
public:
    void Initialize(
            Afire::GameWorld& world,
            const Afire::SharedPtr<Afire::Texture2D>& whitePixelTex,
            Afire::DemoRootCollection& roots);

    void Shutdown(Afire::GameWorld& world) noexcept;

    void SyncToCamera(
            const Afire::Camera2DComponent& camera,
            const Afire::GameObject& cameraOwner,
            float framebufferWidth,
            float framebufferHeight) noexcept;

    void SetHealth(float current, float maximum) noexcept;

private:
    Afire::GameObject* root = nullptr;
    Afire::TransformComponent* rootTr = nullptr;
    Afire::TransformComponent* trackTr = nullptr;
    Afire::TransformComponent* fillTr = nullptr;
    Afire::TransformComponent* glossTr = nullptr;
    Afire::SpriteComponent* fillSpr = nullptr;
    Afire::TextOverlayComponent* healthText = nullptr;

    float currentHealth = 0.0F;
    float maxHealth = 1.0F;
    float barWidthWorld = 8.0F;
    float barHeightWorld = 0.42F;
    float displayedRatio = 1.0F;
    float targetRatio = 1.0F;
    char lastHealthLabel[48]{};
};

}  // namespace Afire::Platformer2D
