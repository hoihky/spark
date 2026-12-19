#include "afire/scene/core/GameWorldAssetStore.hpp"

namespace Afire {

GameWorldAssetStore::GameWorldAssetStore() = default;

GameWorldAssetStore::~GameWorldAssetStore() {
    Shutdown();
}

void GameWorldAssetStore::Start() {
    loader.Start();
}

void GameWorldAssetStore::Shutdown() {
    loader.Shutdown();
}

}  // namespace Afire
