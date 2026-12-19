#include "afire/animation/character/CharacterSimulationPipeline.hpp"

#include "afire/animation/character/KinematicCharacterMotor.hpp"
#include "afire/animation/character/MotionArbitrator.hpp"
#include "afire/ecs/components/character/Character3DBodyComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/engine/FrameTiming.hpp"
#include "afire/physics/3d/CharacterController3D.hpp"
#include "afire/physics/3d/PhysicsQueries3D.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/submit/SkinnedIkService.hpp"

namespace Afire {

void BindPhysicsQueriesForPresentation(GameWorld& world, PhysicsQueryWorld3D* queries) noexcept {
    world.GetSkinnedIkService().SetPhysicsQueryWorld(queries);
}

void RunPreAnimationControllerFirst(const CharacterSimulationPreAnimationParams& params) {
    Character3DBodyComponent& body = params.body;
    body.BeginSimulationFrame();
    body.GetArbitrator().SetGameplayWishVelocity(params.intent.wishVelocityWorld);
    body.GetArbitrator().ApplyGameplayToMotor(body.GetMotor());

    SimulateCharacterControllers3D(params.world, params.timing, params.config.controllerSettings);

    if (params.physicsQueries != nullptr) {
        BindPhysicsQueriesForPresentation(params.world, params.physicsQueries);
    }
}

void ApplyPostAnimationMotion(Character3DBodyComponent& body) {
    body.GetArbitrator().ApplyRootMotionToMotor(body.GetMotor());
}

}  // namespace Afire
