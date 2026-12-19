#include <gtest/gtest.h>

#include "afire/ecs/components/animation/AnimationEventReceiverComponent.hpp"
#include "afire/ecs/components/animation/AnimationEventVfxComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/ParticleEmitterComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/Signal.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "afire/scene/vfx/VfxSubsystemProcess.hpp"

namespace {

TEST(VfxIntegrationP5Test, AnimationEventQueuesVfxPlayRequest) {
    Afire::GameWorld world{};
    Afire::GameObject* actor = world.CreateGameObject();
    actor->AddComponent<Afire::TransformComponent>()->SetTranslation({2.0F, 3.0F, 0.5F});

    Afire::AnimationEventReceiverComponent* receiver = actor->AddComponent<Afire::AnimationEventReceiverComponent>();
    Afire::AnimationEventVfxComponent* vfx = actor->AddComponent<Afire::AnimationEventVfxComponent>();
    vfx->AddBinding("footstep", "explosion");

    Afire::SignalPayload payload{};
    payload.ptr = "footstep";
    actor->EmitSignal(Afire::SignalId::AnimationEvent, payload, receiver);

    Afire::ProcessVfx(world);

    Afire::Array<Afire::SceneParticleInstance> instances{};
    world.Entities().ForEachActive([&instances](Afire::GameObject* object) {
        if (object == nullptr || object->GetName() != Afire::Utf8String("__vfx_pooled")) {
            return;
        }
        if (const Afire::ParticleEmitterComponent* pe = object->GetComponent<Afire::ParticleEmitterComponent>()) {
            pe->CollectInstances(instances);
        }
    });
    EXPECT_GT(instances.GetSize(), 0u);
}

TEST(VfxIntegrationP5Test, AnimationEventVfxSnapshotRoundTrip) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();
    Afire::AnimationEventVfxComponent* vfx = source->AddComponent<Afire::AnimationEventVfxComponent>();
    vfx->AddBinding("land", "impact");
    vfx->SetWorldOffset({0.0F, 0.1F, 0.0F});

    const Afire::IComponentSnapshotHandler* handler =
            Afire::ComponentSnapshotRegistry::Default().Find(Afire::ComponentKind::AnimationEventVfx);
    ASSERT_NE(handler, nullptr);

    Afire::ComponentRecord captured{};
    Afire::SceneCaptureContext captureCtx{};
    ASSERT_TRUE(handler->TryCapture(*source, captureCtx, captured));

    Afire::SceneApplyContext applyCtx{};
    ASSERT_TRUE(handler->TryRestore(*restored, captured, world, applyCtx));

    const Afire::AnimationEventVfxComponent* restoredVfx = restored->GetComponent<Afire::AnimationEventVfxComponent>();
    ASSERT_NE(restoredVfx, nullptr);
    ASSERT_EQ(restoredVfx->GetBindings().GetSize(), 1u);
    EXPECT_STREQ(restoredVfx->GetBindings()[0].eventName.CStr(), "land");
    EXPECT_STREQ(restoredVfx->GetBindings()[0].vfxAssetKey.CStr(), "impact");
}

}  // namespace
