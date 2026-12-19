#pragma once

#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/scene/tilemap/TilemapGridCoordinates.hpp"
#include "afire/scene/tilemap/TilemapObject.hpp"

namespace Afire {

class Platformer2DDemo;
class GameFlowTriggerComponent;
class GameStateComponent;
class GameObject;

/** Dependencies injected into tilemap spawn registry callbacks (demo-local Facade). */
struct Platformer2DSpawnHostContext {
    Platformer2DDemo* demo = nullptr;
    Afire::SharedPtr<Afire::Texture2D> gemTexture{};
    Afire::GameObject* gameFlowObject = nullptr;
    Afire::GameStateComponent* gameState = nullptr;
    float goalHalfW = 1.0F;
    float goalHalfH = 1.0F;
};

class Platformer2DSpawnHost final {
public:
    static void SetContext(const Platformer2DSpawnHostContext& ctx) noexcept;
    static void RegisterHandlers() noexcept;
    static void UnregisterHandlers() noexcept;

private:
    static GameObject* SpawnGem(
            GameWorld& world,
            GameObject& mapOwner,
            const TilemapObjectMarker& marker,
            const TilemapGridFrame& frame);

    static GameObject* SpawnEnemy(
            GameWorld& world,
            GameObject& mapOwner,
            const TilemapObjectMarker& marker,
            const TilemapGridFrame& frame);

    static GameObject* SpawnGoal(
            GameWorld& world,
            GameObject& mapOwner,
            const TilemapObjectMarker& marker,
            const TilemapGridFrame& frame);
};

}  // namespace Afire
