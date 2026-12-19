#pragma once

#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"

namespace {

constexpr std::uint32_t kPlayerAtlasRows = 1U;

using Afire::DemoAssets::KenneyPackTileNumberToAfireLinear;
using Afire::DemoAssets::KenneySimplifiedPlatformerTileUv;
using Afire::DemoAssets::kKenneyTilesheetCols;
using Afire::DemoAssets::kKenneyTilesheetRows;
using Afire::DemoAssets::kPlayerAtlasFallbackCols;
using Afire::DemoAssets::BuildPlatformerEnemyAtlas;
using Afire::DemoAssets::MakeEnemyBulletTextureFallback;
using Afire::DemoAssets::MakeGemTextureFallback;
using Afire::DemoAssets::MakePlayerBulletTextureFallback;
using Afire::DemoAssets::MakePlayerRunAtlasFallback;
using Afire::DemoAssets::TryBuildKenneyPlayerAtlas;
using Afire::DemoAssets::TryLoadKenneyGemCollectible;
using Afire::DemoAssets::TryLoadKenneySimplifiedPlatformerTilesheet;

}  // namespace
