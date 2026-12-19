#pragma once

#include "afire/demo/DemoHelpHud.hpp"
#include "afire/demo/ShellDemoInternalIncludes.hpp"
#include "afire/demo/DemoMode.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"

namespace Afire {

constexpr float kTimeOfDayDemoFovYDeg = 60.0F;

/** Outdoor scene with animated <c>SceneRenderParams::timeOfDay</c> (sunrise → noon → sunset → night → loop). */
class TimeOfDayDemo {
public:
    void Load(Afire::GameWorld& w, Afire::IEngineContext& context);

    void Unload(Afire::GameWorld& w);

    void Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context);

    void Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context);

private:
    [[nodiscard]] Afire::Vector3 ComputeProceduralSkyClearColor(float normalizedTime) const noexcept;
    [[nodiscard]] bool TryPlaceCar(
            Afire::GameWorld& w,
            const char* relativePath,
            const Afire::Vector3& pos,
            float yawRadians,
            float targetMaxExtentM);

    Afire::Array<Afire::GameObject*> roots{};
    Afire::FlyCamera camera{};
    float cycleClockSeconds = 0.0F;
    float cycleDurationSeconds = 90.0F;
    float timeSpeed = 1.0F;
    bool animateTime = true;
    bool ssaoEnabled = true;
    float hudDetailClock = 0.0F;
    bool hudDetailDirty = true;

    void RefreshHudDetail(float timeNorm) noexcept;

    Afire::SharedPtr<Afire::Mesh> groundAsset;
    bool carLoaded = false;

    Afire::GameObject* groundObject = nullptr;
    DemoHelpHud helpHud{};
    Afire::TimeOfDayDriverComponent* timeDriver = nullptr;
    Afire::FogVolumeComponent* fogVolume = nullptr;
    Afire::PostProcessVolumeComponent* postVolume = nullptr;
};

}  // namespace Afire
