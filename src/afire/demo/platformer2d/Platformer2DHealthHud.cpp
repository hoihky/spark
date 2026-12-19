#include "afire/demo/platformer2d/Platformer2DHealthHud.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace Afire::Platformer2D {

namespace {

Afire::SharedPtr<Afire::Texture2D> MakeWhitePixelTexture()
{
    Afire::Texture2D tex(Afire::Utf8String("PlatHudWhitePixel"));
    Afire::Array<std::uint8_t> px;
    px.Resize(4U);
    px[0] = 255;
    px[1] = 255;
    px[2] = 255;
    px[3] = 255;
    tex.SetPixels(1U, 1U, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

}  // namespace

void HealthHud::Initialize(
        Afire::GameWorld& world,
        const Afire::SharedPtr<Afire::Texture2D>& whitePixelTex,
        Afire::DemoRootCollection& roots)
{
    Shutdown(world);
    Afire::SharedPtr<Afire::Texture2D> tex = whitePixelTex;
    if (tex.Get() == nullptr) {
        tex = MakeWhitePixelTexture();
    }

    root = world.Entities().Create();
    root->GetName() = Afire::Utf8String("PlatHealthHud");
    rootTr = root->AddComponent<Afire::TransformComponent>();
    roots.Track(root);

    Afire::GameObject* trackGo = world.Entities().Create();
    trackGo->GetName() = Afire::Utf8String("PlatHealthTrack");
    trackTr = trackGo->AddComponent<Afire::TransformComponent>();
    trackGo->AddComponent<Afire::SpriteComponent>(
            tex,
            Afire::Vector4{0.12F, 0.05F, 0.06F, 0.88F},
            Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            9800);
    roots.Track(trackGo);

    Afire::GameObject* fillGo = world.Entities().Create();
    fillGo->GetName() = Afire::Utf8String("PlatHealthFill");
    fillTr = fillGo->AddComponent<Afire::TransformComponent>();
    fillSpr = fillGo->AddComponent<Afire::SpriteComponent>(
            tex,
            Afire::Vector4{0.88F, 0.14F, 0.16F, 0.96F},
            Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            9801);
    roots.Track(fillGo);

    Afire::GameObject* glossGo = world.Entities().Create();
    glossGo->GetName() = Afire::Utf8String("PlatHealthGloss");
    glossTr = glossGo->AddComponent<Afire::TransformComponent>();
    glossGo->AddComponent<Afire::SpriteComponent>(
            tex,
            Afire::Vector4{1.0F, 0.45F, 0.48F, 0.35F},
            Afire::Vector4{0.0F, 0.0F, 1.0F, 1.0F},
            9802);
    roots.Track(glossGo);

    Afire::GameObject* textGo = world.Entities().Create();
    textGo->GetName() = Afire::Utf8String("PlatHealthText");
    healthText = textGo->AddComponent<Afire::TextOverlayComponent>();
    healthText->SetScreenPosition(Afire::DemoHud::kScreenMargin, Afire::DemoHud::kScreenMargin);
    healthText->SetFontSizePixels(22.0F);
    Afire::DemoHud::Apply(*healthText, true);
    roots.Track(textGo);

    displayedRatio = 1.0F;
    targetRatio = 1.0F;
    lastHealthLabel[0] = '\0';
}

void HealthHud::Shutdown(Afire::GameWorld& /*world*/) noexcept
{
    root = nullptr;
    rootTr = nullptr;
    trackTr = nullptr;
    fillTr = nullptr;
    glossTr = nullptr;
    fillSpr = nullptr;
    healthText = nullptr;
    currentHealth = 0.0F;
    maxHealth = 1.0F;
}

void HealthHud::SyncToCamera(
        const Afire::Camera2DComponent& camera,
        const Afire::GameObject& cameraOwner,
        const float framebufferWidth,
        const float framebufferHeight) noexcept
{
    if (rootTr == nullptr || trackTr == nullptr || fillTr == nullptr || glossTr == nullptr) {
        return;
    }
    const Afire::Camera2D cam = camera.BuildCamera2D(cameraOwner);
    const float halfX = cam.halfExtentY * (framebufferHeight > 1.0e-3F ? (framebufferWidth / framebufferHeight) : 1.0F);
    const float leftX = cam.position.x - halfX;
    const float topY = cam.position.y + cam.halfExtentY;
    const float marginX = 0.55F;
    const float marginY = 0.55F;
    const float textRowWorld =
            framebufferHeight > 1.0e-3F ? (34.0F / framebufferHeight) * (2.0F * cam.halfExtentY) : 0.45F;

    barWidthWorld = std::min(halfX * 1.55F, 13.5F);
    barHeightWorld = 0.42F;
    const float barLeft = leftX + marginX;
    const float barCenterX = barLeft + barWidthWorld * 0.5F;
    const float barY = topY - marginY - textRowWorld;

    displayedRatio += (targetRatio - displayedRatio) * 0.14F;
    const float fillWidth = std::max(0.08F, barWidthWorld * displayedRatio);

    rootTr->SetTranslation({barCenterX, barY, 0.2F});

    trackTr->SetTranslation({barCenterX, barY, 0.201F});
    trackTr->SetScale({barWidthWorld, barHeightWorld, 1.0F});

    const float fillLeft = barLeft + fillWidth * 0.5F;
    fillTr->SetTranslation({fillLeft, barY, 0.202F});
    fillTr->SetScale({fillWidth, barHeightWorld * 0.82F, 1.0F});

    glossTr->SetTranslation({fillLeft, barY + barHeightWorld * 0.14F, 0.203F});
    glossTr->SetScale({fillWidth * 0.98F, barHeightWorld * 0.22F, 1.0F});

    if (fillSpr != nullptr) {
        const float ratio = std::clamp(targetRatio, 0.0F, 1.0F);
        const Afire::Vector3 low{0.92F, 0.18F, 0.16F};
        const Afire::Vector3 mid{0.95F, 0.55F, 0.12F};
        const Afire::Vector3 high{0.28F, 0.82F, 0.34F};
        Afire::Vector3 rgb = low;
        if (ratio > 0.55F) {
            rgb = high;
        } else if (ratio > 0.28F) {
            rgb = mid;
        }
        fillSpr->SetTint({rgb.x, rgb.y, rgb.z, 0.96F});
    }

    if (healthText != nullptr) {
        healthText->SetScreenPosition(Afire::DemoHud::kScreenMargin, Afire::DemoHud::kScreenMargin);
        char label[48];
        std::snprintf(
                label,
                sizeof(label),
                "HP %.0f / %.0f",
                static_cast<double>(currentHealth),
                static_cast<double>(maxHealth));
        if (std::strncmp(label, lastHealthLabel, sizeof(label)) != 0) {
            std::snprintf(lastHealthLabel, sizeof(lastHealthLabel), "%s", label);
            healthText->SetText(Afire::Utf8String(label));
        }
    }
}

void HealthHud::SetHealth(const float current, const float maximum) noexcept
{
    currentHealth = current;
    maxHealth = maximum;
    if (maximum <= 1.0e-4F) {
        targetRatio = 0.0F;
        return;
    }
    targetRatio = std::clamp(current / maximum, 0.0F, 1.0F);
}

}  // namespace Afire::Platformer2D
