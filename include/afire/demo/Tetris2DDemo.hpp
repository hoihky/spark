#pragma once

#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/DemoProceduralSound.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/rendering/BlendModeComponent.hpp"
#include "afire/ecs/components/rendering/SpriteComponent.hpp"
#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/render/scene/SceneBlendMode.hpp"

#include <algorithm>
#include <cstdint>

namespace Afire {

namespace Detail {

/**
 * Cell offsets (ox, oy) from anchor; grid row 0 is the bottom of the well, oy increases toward the top.
 * Order: I, O, T, S, Z, J, L — four clockwise rotations each.
 */
constexpr std::int8_t kPieceCells[7][4][4][2] = {
        // I
        { {{0, 0}, {1, 0}, {2, 0}, {3, 0}},
          {{1, 0}, {1, 1}, {1, 2}, {1, 3}},
          {{0, 0}, {1, 0}, {2, 0}, {3, 0}},
          {{2, 0}, {2, 1}, {2, 2}, {2, 3}} },
        // O
        { {{0, 0}, {1, 0}, {0, 1}, {1, 1}},
          {{0, 0}, {1, 0}, {0, 1}, {1, 1}},
          {{0, 0}, {1, 0}, {0, 1}, {1, 1}},
          {{0, 0}, {1, 0}, {0, 1}, {1, 1}} },
        // T
        { {{1, 0}, {0, 1}, {1, 1}, {2, 1}},
          {{0, 0}, {1, 0}, {1, 1}, {1, 2}},
          {{0, 1}, {1, 1}, {2, 1}, {1, 2}},
          {{1, 0}, {1, 1}, {2, 1}, {1, 2}} },
        // S
        { {{1, 0}, {2, 0}, {0, 1}, {1, 1}},
          {{1, 0}, {1, 1}, {2, 1}, {2, 2}},
          {{1, 1}, {2, 1}, {0, 2}, {1, 2}},
          {{0, 0}, {0, 1}, {1, 1}, {1, 2}} },
        // Z
        { {{0, 0}, {1, 0}, {1, 1}, {2, 1}},
          {{2, 0}, {1, 1}, {2, 1}, {1, 2}},
          {{0, 1}, {1, 1}, {1, 2}, {2, 2}},
          {{1, 0}, {0, 1}, {1, 1}, {0, 2}} },
        // J
        { {{0, 0}, {0, 1}, {1, 1}, {2, 1}},
          {{1, 0}, {2, 0}, {1, 1}, {1, 2}},
          {{0, 1}, {1, 1}, {2, 1}, {2, 2}},
          {{1, 0}, {1, 1}, {0, 2}, {1, 2}} },
        // L
        { {{2, 0}, {0, 1}, {1, 1}, {2, 1}},
          {{1, 0}, {1, 1}, {1, 2}, {2, 2}},
          {{0, 1}, {1, 1}, {2, 1}, {0, 2}},
          {{0, 0}, {1, 0}, {1, 1}, {1, 2}} },
};
[[nodiscard]] Afire::SharedPtr<Afire::Texture2D> MakeTetrisBlockAtlas();

}  // namespace Detail

/**
 * Classic-style Tetris using Camera2D + TilemapComponent (colored atlas tiles) and TextOverlay HUD.
 * Controls: arrows move/soft drop, Up / X rotate CW, Space hard drop, R restart when game over.
 */
class Tetris2DDemo {
public:
    static constexpr int kCols = 10;
    static constexpr int kRows = 22;
    static constexpr float kTileWorld = 1.0F;

    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);


    void Unload(Afire::GameWorld& w);


    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world);


    void Render(Afire::Scene& /*scene*/, Afire::GameWorld& world, Afire::IEngineContext& context);


private:
    static std::uint32_t timingHackU32(Afire::IEngineContext& context);


    void RandSeed(std::uint32_t s) noexcept;

    [[nodiscard]] std::uint32_t RandU32() noexcept;

    [[nodiscard]] int RandPieceKind() noexcept;


    void ResetGame();


    void SpawnPiece();


    [[nodiscard]] bool Fits(int kind, int rot, int ax, int ay) const noexcept;


    [[nodiscard]] bool TryMove(int dx, int dy) noexcept;


    void TryRotate(Afire::IEngineContext& context) noexcept;


    void LockPiece(Afire::IEngineContext& context, Afire::GameWorld& world);


    [[nodiscard]] int ClearLines(Afire::GameWorld& world);

    void SpawnLockVfx(Afire::GameWorld& world) const noexcept;
    void SpawnLineClearVfx(Afire::GameWorld& world, int rowY, int clearedCount) const noexcept;

    [[nodiscard]] static Afire::Vector3 GridCellCenter(int gx, int gy) noexcept;


    void PushBoardToTilemap();

    void UpdateGhostSprites();

    void UpdateBoardPad();

    [[nodiscard]] static Afire::Vector4 TileUv(std::uint16_t tileId) noexcept;


    Afire::Array<Afire::GameObject*> roots{};
    Afire::Camera2D camera{};
    Afire::SharedPtr<Afire::Texture2D> atlasTex{};
    Afire::GameObject* boardGo = nullptr;
    Afire::TilemapComponent* tilemap = nullptr;
    Afire::GameObject* fpsHudObject = nullptr;
    Afire::TextOverlayComponent* fpsText = nullptr;
    Afire::GameObject* boardPadGo = nullptr;
    Afire::Array<Afire::GameObject*> ghostCells{};
    Afire::GameObject* lineFlashGo = nullptr;
    float lineFlashT = 0.0F;
    float lockPulseT = 0.0F;
    float cameraShakeT = 0.0F;
    float cameraShakeMag = 0.0F;

    Afire::Array<std::uint8_t> grid{};
    int anchorX = 0;
    int anchorY = 0;
    int curKind = 0;
    int curRot = 0;
    float fallAccum = 0.0F;
    int score = 0;
    int linesCleared = 0;
    int level = 1;
    bool gameOver = false;
    std::uint32_t rng = 1;

    Afire::SoundEngine* audioEngine = nullptr;

};

}  // namespace Afire
