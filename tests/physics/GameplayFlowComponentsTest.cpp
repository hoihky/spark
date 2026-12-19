#include <gtest/gtest.h>

#include <GLFW/glfw3.h>

#include "afire/ecs/components/animation/SpriteAnimationEventReceiverComponent.hpp"
#include "afire/ecs/components/camera/ScreenShakeComponent.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/gameplay/GameStateComponent.hpp"
#include "afire/ecs/components/input/InputActionMapComponent.hpp"
#include "afire/ecs/components/rendering/ParallaxLayerComponent.hpp"
#include "afire/scene/core/GameWorld.hpp"

TEST(GameplayFlowComponents, ParallaxLayerFollowsCamera) {
    Afire::GameWorld world{};
    Afire::GameObject* camera = world.CreateGameObject();
    Afire::TransformComponent* cameraTr = camera->AddComponent<Afire::TransformComponent>();
    cameraTr->SetTranslation({10.0F, 0.0F, 0.0F});

    Afire::GameObject* sky = world.CreateGameObject();
    Afire::TransformComponent* skyTr = sky->AddComponent<Afire::TransformComponent>();
    skyTr->SetTranslation({0.0F, 4.0F, -0.4F});
    auto* parallax = sky->AddComponent<Afire::ParallaxLayerComponent>();
    parallax->SetCameraReference(camera);
    parallax->SetAnchorWorld({0.0F, 0.0F, 0.0F});
    parallax->SetFactorX(0.25F);

    Afire::ParallaxLayerComponent::Tick(*parallax, *sky, 0.0F, 0.0F);
    const Afire::Vector3 pos = skyTr->GetLocalTransform().translation;
    EXPECT_NEAR(pos.x, 2.5F, 1.0e-3F);
}

TEST(GameplayFlowComponents, ScreenShakeImpulseDecays) {
    Afire::ScreenShakeComponent shake{};
    shake.AddImpulse({0.4F, 0.2F}, 0.25F, 30.0F);
    shake.Tick(0.05F);
    EXPECT_GT(shake.GetOffset().LengthSquared(), 0.0F);
    shake.Tick(0.30F);
    EXPECT_LT(shake.GetOffset().LengthSquared(), 1.0e-4F);
}

TEST(GameplayFlowComponents, GameStateTransitionInvokesCallback) {
    Afire::GameWorld world{};
    Afire::GameObject* manager = world.CreateGameObject();
    auto* state = manager->AddComponent<Afire::GameStateComponent>(Afire::GameFlowState::Playing);
    bool transitioned = false;
    state->SetOnTransition([&](Afire::GameFlowState, Afire::GameFlowState next, Afire::GameObject&) {
        if (next == Afire::GameFlowState::Victory) {
            transitioned = true;
        }
    });
    EXPECT_TRUE(state->RequestState(Afire::GameFlowState::Victory));
    EXPECT_TRUE(transitioned);
    EXPECT_TRUE(state->IsState(Afire::GameFlowState::Victory));
}

TEST(GameplayFlowComponents, GameStatePushPopStack) {
    Afire::GameWorld world{};
    Afire::GameObject* manager = world.CreateGameObject();
    auto* state = manager->AddComponent<Afire::GameStateComponent>(Afire::GameFlowState::Playing);
    state->PushState(Afire::GameFlowState::Paused);
    EXPECT_TRUE(state->IsState(Afire::GameFlowState::Paused));
    EXPECT_TRUE(state->PopState());
    EXPECT_TRUE(state->IsState(Afire::GameFlowState::Playing));
}

TEST(GameplayFlowComponents, InputActionMapFindsBindings) {
    Afire::InputActionMapComponent map{};
    map.BindAxis1D("MoveX", GLFW_KEY_A, GLFW_KEY_D, GLFW_KEY_LEFT, GLFW_KEY_RIGHT);
    map.BindButton("Jump", GLFW_KEY_SPACE, GLFW_KEY_W);
    EXPECT_NE(map.FindAction("MoveX"), nullptr);
    EXPECT_NE(map.FindAction("Jump"), nullptr);
    EXPECT_EQ(map.FindAction("Missing"), nullptr);
}

TEST(GameplayFlowComponents, SpriteAnimationEventReceiverStoresMarkers) {
    Afire::SpriteAnimationEventReceiverComponent receiver{};
    receiver.AddMarker(1, 0.5F, "footstep");
    receiver.AddMarker(2, 0.25F, "swing");
    EXPECT_EQ(receiver.GetMarkers().GetSize(), 2U);
    EXPECT_STREQ(receiver.GetMarkers()[0].eventName.CStr(), "footstep");
}
