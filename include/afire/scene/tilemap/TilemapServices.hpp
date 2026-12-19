#pragma once

/** Facade include for tilemap editor / pipeline service classes (prefer over free functions). */
#include "afire/scene/tilemap/TileAnimationResolve.hpp"
#include "afire/scene/tilemap/TileAutotileBake.hpp"
#include "afire/scene/tilemap/TilemapObjectSpawnRegistry.hpp"
#include "afire/scene/tilemap/TmxImporter.hpp"
#include "afire/scene/tilemap/TilemapBrush.hpp"
#include "afire/scene/tilemap/TilemapDerivedDataRebake.hpp"
#include "afire/scene/tilemap/TilemapDocumentApply.hpp"
#include "afire/scene/tilemap/TilemapDocumentCapture.hpp"
#include "afire/scene/tilemap/TilemapDocumentSerializer.hpp"
#include "afire/scene/tilemap/TilemapEditSession.hpp"
#include "afire/scene/tilemap/TilemapEditValidator.hpp"
#include "afire/scene/tilemap/TilemapAfireMapExporter.hpp"
#include "afire/scene/tilemap/TilemapGameplayGridBake.hpp"
#include "afire/scene/tilemap/TilemapGameplayRules.hpp"
#include "afire/scene/tilemap/TilemapObjectQuery.hpp"
#include "afire/scene/tilemap/TilemapPick.hpp"
