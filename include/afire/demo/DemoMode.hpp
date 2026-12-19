#pragma once

#include "afire/math/Constants.hpp"

#include <cstdint>

namespace Afire {

/** Uniform scale for unit cube [-1,1]³; local translation.y = kCubeScale places bottom on y=0. */
constexpr float kCubeScale = 1.0F;
constexpr float kCubeSpinRadPerSec = TwoPi * 0.35F;

enum class DemoMode : std::uint8_t {
    Menu,
    ThreeD,
    Sky,
    Particles,
    Terrain,
    Character,
    Platformer2D,
    BroadPhase2D,
    Maze3D,
    PhysicsBall3D,
    SteeringShowcase3D,
    SceneEditor3D,
    ToonShading,
    MaterialShowcase3D,
    TimeOfDay,
    Tetris2D,
    Connect3,
    SpaceInvaders2D,
    RenderLayers2D,
    TilemapShowcase2D,
    ImGuiShowcase,
    GltfSamples3D,
    ModelViewer3D,
    WaterLake,
    VfxShowcase2D,
    GameFlow2DProductPath,
    FoliageWind,
    GrassFieldTerrain,
    PhysicsShowcase3D,
    AfirePixShowcase2D,
    SkinnedMultiMaterial3D,
    FpsCampaign3D,
    ForgeShowcase3D,
#if AFIRE_HAS_EDITOR
    AfireEditor,
#endif
};

}  // namespace Afire
