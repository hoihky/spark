#include "spark/gameplay/fps/FpsEncounterDirector.hpp"

#include "spark/ai/AiSubsystem.hpp"
#include "spark/ecs/components/ai/PerceptionSensorComponent.hpp"
#include "spark/ecs/components/world/EncounterMarkerComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace Spark {

void FpsEncounterDirector::Tick(
        GameWorld& world,
        const SceneInstanceId mapInstance,
        GameObject* player) noexcept {
    if (mapInstance == kInvalidSceneInstanceId || player == nullptr) {
        statusLine = Utf8String("idle");
        return;
    }
    AiSubsystem::ProcessPerception(world);

    bool playerSeen = false;
    world.Entities().ForEach([&](GameObject* object) {
        if (playerSeen || object == nullptr || object->GetSceneInstanceId() != mapInstance) {
            return;
        }
        const auto* marker = object->GetComponent<EncounterMarkerComponent>();
        auto* sensor = object->GetComponent<PerceptionSensorComponent>();
        if (sensor == nullptr || !sensor->IsEnabled()) {
            return;
        }
        if (marker != nullptr && !marker->IsEnabled()) {
            return;
        }
        const Array<GameObject*>& detected = sensor->GetDetectedObjects();
        for (std::size_t i = 0; i < detected.GetSize(); ++i) {
            if (detected[i] == player) {
                playerSeen = true;
                if (marker != nullptr && !marker->GetEncounterId().IsEmpty()) {
                    statusLine = marker->GetEncounterId();
                } else {
                    statusLine = object->GetName();
                }
                break;
            }
        }
    });

    if (playerSeen) {
        ++alertedTicks;
    } else {
        alertedTicks = 0;
        statusLine = Utf8String("idle");
    }
}

}  // namespace Spark