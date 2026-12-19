#include "afire/ecs/components/foliage/WindEnvironmentComponent.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/foliage/WindSubsystem.hpp"

namespace Afire {

void WindEnvironmentComponent::OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) {
    (void)context;
    GameWorld& world = owner.GetWorld();
    world.GetWindSubsystem().ApplyEnvironmentSettings(settings);
    world.GetWindSubsystem().AdvanceSimulation(timing.deltaTimeSeconds);
}

}  // namespace Afire
