#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/DemoMode.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"

#include <cstdint>

namespace Afire {

class GameWorld;

class ThreeDDemo {
public:
    /** Queue glTF assets for background load (safe to call from the launcher before entering the demo). */
    static void RequestGltfAssets(Afire::GameWorld& world) noexcept;

    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);


    void Unload(Afire::GameWorld& w);


    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context);


    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);


private:
    enum class PendingGltfKind : std::uint8_t { Hero, Chair, Fox };

    struct PendingGltfLoad {
        Afire::Utf8String path;
        PendingGltfKind kind = PendingGltfKind::Hero;
        bool spawned = false;
    };

    void PollPendingGltfLoads(Afire::GameWorld& w);
    void SpawnHero(Afire::GameWorld& w, const Afire::GltfAsset& asset, const Afire::Utf8String& path);
    void SpawnChair(Afire::GameWorld& w, const Afire::GltfAsset& asset, const Afire::Utf8String& path);
    void SpawnFox(Afire::GameWorld& w, const Afire::SkinnedGltfAsset& asset, const Afire::Utf8String& path);

    Afire::Array<PendingGltfLoad> pendingGltfLoads{};
    Afire::GameWorld* loadedWorld = nullptr;
    Afire::Array<Afire::GameObject*> roots{};

    Afire::FlyCamera camera;
    float cubeYawRadians = 0.0F;

    Afire::SharedPtr<Afire::Mesh> unitCubeAsset;
    Afire::SharedPtr<Afire::Mesh> heroMeshAsset;
    Afire::SharedPtr<Afire::Mesh> chairMeshAsset;
    Afire::SharedPtr<Afire::Mesh> groundAsset;
    Afire::SharedPtr<Afire::Texture2D> checkerTex;
    Afire::SharedPtr<Afire::Texture2D> brickTex;
    Afire::GameObject* groundObject = nullptr;
    Afire::GameObject* cubeObject = nullptr;
    DemoHelpHud helpHud{};

};

}  // namespace Afire
