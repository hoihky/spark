#pragma once

#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/DemoProceduralSound.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/animation/SpriteAnimatorComponent.hpp"
#include "afire/ecs/components/rendering/BlendModeComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/render/scene/SceneBlendMode.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace Afire {

namespace Detail {

/** Kenney space shooter sheet: 10×10 grid of 8×8 ships on an 80×80 texture. */
static constexpr std::uint32_t kShipCols = 10U;
static constexpr std::uint32_t kShipRows = 10U;
/** Projectile sheet: 6×10 grid of 8×8 shots. */
static constexpr std::uint32_t kProjectileCols = 6U;
static constexpr std::uint32_t kProjectileRows = 10U;
static constexpr std::uint32_t kPlayerShipFrame = 59U;
static constexpr std::uint32_t kPlayerBulletFrame = 25U;
static constexpr std::uint32_t kEnemyBulletFrame = 27U;

/** World scale for bundled 8×8 pixel art. */
static constexpr float kBundledAlienScale = 0.76F;
static constexpr float kBundledPlayerScale = 0.92F;
static constexpr float kBundledPlayerShadowScale = 0.96F;
static constexpr float kBundledPlayerBulletScale = 0.56F;
static constexpr float kBundledEnemyBulletScale = 0.52F;

[[nodiscard]] inline Afire::SharedPtr<Afire::Texture2D> MakeSpaceInvadersAtlas() {
    constexpr std::uint32_t tw = 16;
    constexpr std::uint32_t au = 2;
    constexpr std::uint32_t av = 2;
    constexpr std::uint32_t w = au * tw;
    constexpr std::uint32_t h = av * tw;
    Afire::Texture2D tex(Afire::Utf8String("SpaceInvadersFxAtlas"));
    Afire::Array<std::uint8_t> px;
    px.Resize(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4U);
    const Afire::Vector3 palette[4] = {
            {0.35F, 0.92F, 0.42F},
            {0.78F, 0.38F, 0.95F},
            {0.35F, 0.88F, 0.98F},
            {0.98F, 0.92F, 0.28F},
    };
    for (std::uint32_t ty = 0; ty < av; ++ty) {
        for (std::uint32_t tx = 0; tx < au; ++tx) {
            const std::uint32_t id = ty * au + tx;
            const Afire::Vector3& c = palette[std::min<std::uint32_t>(id, 3U)];
            for (std::uint32_t py = 0; py < tw; ++py) {
                for (std::uint32_t px0 = 0; px0 < tw; ++px0) {
                    const float fx = (static_cast<float>(px0) + 0.5F) / static_cast<float>(tw) - 0.5F;
                    const float fy = (static_cast<float>(py) + 0.5F) / static_cast<float>(tw) - 0.5F;
                    const float r = std::sqrt(fx * fx + fy * fy);
                    Afire::Vector3 out = c;
                    if (r > 0.46F) {
                        out = out * 0.45F;
                    }
                    const std::uint32_t gx = tx * tw + px0;
                    const std::uint32_t gy = ty * tw + py;
                    const std::size_t di = (static_cast<std::size_t>(gy) * w + gx) * 4U;
                    px[di] = static_cast<std::uint8_t>(std::min(255.0F, out.x * 255.0F));
                    px[di + 1U] = static_cast<std::uint8_t>(std::min(255.0F, out.y * 255.0F));
                    px[di + 2U] = static_cast<std::uint8_t>(std::min(255.0F, out.z * 255.0F));
                    px[di + 3U] = 255;
                }
            }
        }
    }
    tex.SetPixels(w, h, Afire::MoveTemp(px));
    return Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(tex));
}

[[nodiscard]] inline Afire::Vector4 ShipUv(const std::uint32_t frame) noexcept {
    return SpriteAnimatorComponent::ComputeUniformGridUv(kShipCols, kShipRows, frame);
}

[[nodiscard]] inline Afire::Vector4 ShipUvFlipV(const std::uint32_t frame) noexcept {
    const Afire::Vector4 uv = ShipUv(frame);
    return {uv.x, uv.w, uv.z, uv.y};
}

[[nodiscard]] inline Afire::Vector4 ProjectileUv(const std::uint32_t frame) noexcept {
    return SpriteAnimatorComponent::ComputeUniformGridUv(kProjectileCols, kProjectileRows, frame);
}

[[nodiscard]] inline Afire::Vector4 LegacyAtlasUv(const std::uint32_t cell) noexcept {
    const std::uint32_t c = cell % 4U;
    const float u0 = static_cast<float>(c % 2U) * 0.5F;
    const float v0 = static_cast<float>(c / 2U) * 0.5F;
    return {u0, v0, u0 + 0.5F, v0 + 0.5F};
}

[[nodiscard]] inline std::uint32_t AlienShipFrame(const int gj, const int gi, const bool animPhase) noexcept {
    static constexpr std::uint32_t kRowFrames[4][3] = {
            {86U, 87U, 88U},
            {56U, 57U, 59U},
            {54U, 55U, 58U},
            {44U, 45U, 46U},
    };
    static constexpr std::uint32_t kAltFrames[4][3] = {
            {96U, 97U, 89U},
            {66U, 67U, 69U},
            {64U, 65U, 68U},
            {44U, 45U, 46U},
    };
    const int row = std::clamp(gj, 0, 3);
    const std::size_t variant = static_cast<std::size_t>(gi % 3);
    return animPhase ? kAltFrames[row][variant] : kRowFrames[row][variant];
}

}  // namespace Detail

/**
 * Minimal Space Invaders–style shooter: Camera2D + sprite atlas, fleet sidestep + descent, player shots,
 * random enemy return fire. World +Y is **up** on screen here (player uses **small** y at the bottom, fleet
 * uses **large** y at the top). Arrows move, Space shoots, R restarts. ESC returns to menu (handled by shell).
 */
class SpaceInvaders2DDemo {
public:
    static constexpr float kWorldW = 24.0F;
    static constexpr float kWorldH = 26.0F;
    static constexpr int kAlienCols = 10;
    static constexpr int kAlienRows = 4;
    static constexpr int kMaxPlayerBullets = 14;
    static constexpr int kMaxEnemyBullets = 10;

    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);


    void Unload(Afire::GameWorld& w);


    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world);


    void Render(Afire::Scene& /*scene*/, Afire::GameWorld& world, Afire::IEngineContext& context);


private:
    struct AlienSlot {
        Afire::GameObject* go = nullptr;
        Afire::TransformComponent* tr = nullptr;
        Afire::SpriteComponent* spr = nullptr;
        bool alive = false;
        int gi = 0;
        int gj = 0;
    };

    struct BulletSlot {
        bool active = false;
        Afire::GameObject* go = nullptr;
        Afire::TransformComponent* tr = nullptr;
        Afire::SpriteComponent* spr = nullptr;
        float cx = 0.0F;
        float cy = 0.0F;
        float vx = 0.0F;
        float vy = 0.0F;
    };

    struct ExplosionSlot {
        bool active = false;
        Afire::GameObject* go = nullptr;
        Afire::TransformComponent* tr = nullptr;
        Afire::SpriteComponent* spr = nullptr;
        float timeLeft = 0.0F;
        float duration = 0.42F;
        float startScale = 1.4F;
    };

    static std::uint32_t timingHackU32(Afire::IEngineContext& context);


    void RandSeed(std::uint32_t s) noexcept;

    [[nodiscard]] std::uint32_t RandU32() noexcept;


    void ResetRound() noexcept;


    void SyncAlienTransforms(bool animPhase) noexcept;


    static void DeactivateBullet(BulletSlot& b) noexcept;


    [[nodiscard]] bool TrySpawnPlayerBullet() noexcept;


    void TrySpawnEnemyBullet() noexcept;


    static bool BoxOverlap(float ax, float ay, float ahx, float ahy, float bx, float by, float bhx, float bhy) noexcept;


    [[nodiscard]] static float AlienWorldY(float fleetYVal, int gj) noexcept;


    void ResolveCollisions(Afire::IEngineContext& context, Afire::GameWorld& world) noexcept;

    void SpawnHitVfx(Afire::GameWorld& world, float worldX, float worldY, int alienRow) noexcept;
    void SpawnPlayerShootVfx(Afire::GameWorld& world) noexcept;
    void SpawnPlayerDamageVfx(Afire::GameWorld& world) noexcept;
    void SpawnWinVfx(Afire::GameWorld& world) noexcept;
    void SpawnFleetDropVfx(Afire::GameWorld& world) noexcept;

    void SpawnExplosion(float worldX, float worldY, int alienRow) noexcept;

    void UpdatePlayerShadow() noexcept;

    [[nodiscard]] static Afire::Vector4 ExplosionTintForRow(int alienRow) noexcept;

    void TickExplosions(float dt) noexcept;


    static constexpr float kStepX = 1.75F;
    static constexpr float kStepY = 1.15F;
    /** Aliens that reach this y or below (near the player) end the game. */
    static constexpr float kLoseLineY = 3.85F;

    Afire::Array<Afire::GameObject*> roots{};
    Afire::Camera2D camera{};
    Afire::SharedPtr<Afire::Texture2D> shipsTex{};
    Afire::SharedPtr<Afire::Texture2D> projectilesTex{};
    Afire::SharedPtr<Afire::Texture2D> fxTex{};
    bool usingBundledShipArt = false;
    bool usingBundledProjectileArt = false;
    Afire::GameObject* hudGo = nullptr;
    Afire::TextOverlayComponent* hudText = nullptr;
    Afire::GameObject* playerGo = nullptr;
    Afire::TransformComponent* playerTr = nullptr;
    Afire::SpriteComponent* playerSpr = nullptr;
    Afire::GameObject* playerShadowGo = nullptr;
    Afire::Array<AlienSlot> aliens{};
    Afire::Array<BulletSlot> playerBullets{};
    Afire::Array<BulletSlot> enemyBullets{};
    Afire::Array<ExplosionSlot> explosions{};

    Afire::SoundEngine* audioEngine = nullptr;

    float playerX = 0.0F;
    float playerY = 2.45F;
    float fleetX = 0.0F;
    float fleetY = 0.0F;
    float fleetVelX = 4.2F;
    float fireCooldown = 0.0F;
    float enemyFireTimer = 0.4F;
    int score = 0;
    int lives = 3;
    int gamePhase = 0;
    float cameraShakeT = 0.0F;
    float cameraShakeMag = 0.0F;
    bool winVfxPlayed = false;
    std::uint32_t rng = 1;

};

}  // namespace Afire
