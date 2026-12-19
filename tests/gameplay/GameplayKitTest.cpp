#include <gtest/gtest.h>

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/gameplay/GameplayInventoryCollectorComponent.hpp"
#include "afire/ecs/components/gameplay/GameplayTeamComponent.hpp"
#include "afire/ecs/components/gameplay/HealthComponent.hpp"
#include "afire/ecs/components/gameplay/InteractableComponent.hpp"
#include "afire/ecs/components/gameplay/PickupComponent.hpp"
#include "afire/ecs/Signal.hpp"
#include "afire/gameplay/Combat3D.hpp"
#include "afire/gameplay/DamageTypes.hpp"
#include "afire/gameplay/FloatingCombatTextPresenter.hpp"
#include "afire/gameplay/GameplayDamageEvent.hpp"
#include "afire/scene/camera/Camera2D.hpp"
#include "afire/scene/camera/WorldSpaceScreenProject.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/gameplay/GameplayInteractionProcessor.hpp"
#include "afire/gameplay/GameplayItemStack.hpp"
#include "afire/gameplay/GameplayPickupDelivery.hpp"
#include "afire/gameplay/GameplayTeamId.hpp"
#include "afire/scene/core/GameWorld.hpp"

TEST(GameplayKit, TeamPolicyBlocksFriendlyDamage) {
    Afire::GameWorld world{};
    Afire::GameObject* allyA = world.CreateGameObject();
    allyA->AddComponent<Afire::HealthComponent>(10.0F);
    allyA->AddComponent<Afire::GameplayTeamComponent>()->SetGameplayTeam(Afire::GameplayTeamId{1});

    Afire::GameObject* allyB = world.CreateGameObject();
    allyB->AddComponent<Afire::HealthComponent>(10.0F);
    allyB->AddComponent<Afire::GameplayTeamComponent>()->SetGameplayTeam(Afire::GameplayTeamId{1});

    const float applied = Afire::Combat3DTarget{*allyB}.ApplyDamage(allyA, 5.0F);
    EXPECT_FLOAT_EQ(applied, 0.0F);
    EXPECT_FLOAT_EQ(allyB->GetComponent<Afire::HealthComponent>()->GetCurrent(), 10.0F);
}

TEST(GameplayKit, TeamPolicyAllowsEnemyDamage) {
    Afire::GameWorld world{};
    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::GameplayTeamComponent>()->SetGameplayTeam(Afire::GameplayTeamId{1});

    Afire::GameObject* enemy = world.CreateGameObject();
    enemy->AddComponent<Afire::HealthComponent>(10.0F);
    enemy->AddComponent<Afire::GameplayTeamComponent>()->SetGameplayTeam(Afire::GameplayTeamId{2});

    const float applied = Afire::Combat3DTarget{*enemy}.ApplyDamage(player, 4.0F);
    EXPECT_GT(applied, 0.0F);
}

TEST(GameplayKit, DamageEventParsesDamageAppliedSignal) {
    Afire::GameWorld world{};
    Afire::GameObject* target = world.CreateGameObject();
    Afire::GameObject* instigator = world.CreateGameObject();

    Afire::DamageSignalPayload payload{};
    payload.amount = 7.0F;
    payload.applied = 5.0F;
    payload.instigator = instigator;
    payload.target = target;

    Afire::SignalPayload signal{};
    signal.ptr = &payload;

    Afire::GameplayDamageEvent event{};
    EXPECT_TRUE(Afire::GameplayDamageEvent::TryFromSignal(Afire::SignalId::DamageApplied, signal, event));
    EXPECT_FLOAT_EQ(event.GetRequestedAmount(), 7.0F);
    EXPECT_FLOAT_EQ(event.GetAppliedAmount(), 5.0F);
    EXPECT_EQ(event.GetInstigator(), instigator);
    EXPECT_EQ(event.GetTarget(), target);
}

TEST(GameplayKit, InteractionProcessorPicksNearestInteractable) {
    Afire::GameWorld world{};
    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.0F, 0.0F, 0.0F});

    Afire::GameObject* farChest = world.CreateGameObject();
    farChest->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{50.0F, 0.0F, 0.0F});
    auto* farInteract = farChest->AddComponent<Afire::InteractableComponent>();
    farInteract->SetInteractionRadius(2.0F);

    Afire::GameObject* nearChest = world.CreateGameObject();
    nearChest->AddComponent<Afire::TransformComponent>()->SetTranslation(Afire::Vector3{0.5F, 0.0F, 0.0F});
    auto* nearInteract = nearChest->AddComponent<Afire::InteractableComponent>();
    nearInteract->SetInteractionRadius(2.0F);

    bool nearTriggered = false;
    nearInteract->SetOnInteract([&](Afire::GameObject& /*instigator*/) { nearTriggered = true; });

    Afire::GameplayInteractionProcessor processor{};
    EXPECT_TRUE(processor.ProcessInteractPress(world, *player));
    EXPECT_TRUE(nearTriggered);
}

TEST(GameplayKit, PickupDeliversToInventoryCollector) {
    Afire::GameWorld world{};
    Afire::GameObject* player = world.CreateGameObject();
    player->AddComponent<Afire::GameplayInventoryCollectorComponent>();

    Afire::GameObject* gem = world.CreateGameObject();
    auto* pickup = gem->AddComponent<Afire::PickupComponent>();
    pickup->SetItemId("gem");
    pickup->SetQuantity(3);
    pickup->SetAutoCollectOnTriggerEnter(false);

    int collectedQty = 0;
    player->GetComponent<Afire::GameplayInventoryCollectorComponent>()->SetOnItemReceived(
            [&](Afire::GameObject& /*owner*/, const Afire::GameplayItemStack& stack) {
                collectedQty = stack.GetQuantity();
            });

    EXPECT_TRUE(pickup->TryCollect(*player));
    EXPECT_EQ(collectedQty, 3);
}

TEST(GameplayKit, PickupDeliveryFindsCollectorOnChild) {
    Afire::GameWorld world{};
    Afire::GameObject* player = world.CreateGameObject();
    Afire::GameObject* bag = world.CreateGameObject();
    bag->SetParent(player);
    bag->AddComponent<Afire::GameplayInventoryCollectorComponent>();

    EXPECT_TRUE(Afire::GameplayPickupDelivery::TryDeliverToCollector(*player, "coin", 2, nullptr));
}

TEST(GameplayKit, WorldSpaceScreenProjectMatchesCamera2D) {
    Afire::Camera2D cam{};
    cam.position = {4.0F, 2.0F, 0.0F};
    cam.halfExtentY = 5.0F;
    constexpr float fbW = 800.0F;
    constexpr float fbH = 600.0F;
    const Afire::Matrix4 vp = cam.ViewProjection(fbW, fbH);

    float sxCam = 0.0F;
    float syCam = 0.0F;
    ASSERT_TRUE(cam.TryWorldXYToScreen(4.0F, 2.0F, fbW, fbH, sxCam, syCam));

    float sx = 0.0F;
    float sy = 0.0F;
    ASSERT_TRUE(Afire::TryWorldToScreenPixels(vp, {4.0F, 2.0F, 0.0F}, fbW, fbH, sx, sy));
    EXPECT_NEAR(sx, sxCam, 0.5F);
    EXPECT_NEAR(sy, syCam, 0.5F);
    EXPECT_NEAR(sx, fbW * 0.5F, 1.0F);
    EXPECT_NEAR(sy, fbH * 0.5F, 1.0F);
}

TEST(GameplayKit, FloatingCombatTextPresenterAppendsOverlayText) {
    Afire::FloatingCombatTextPresenter presenter{};
    presenter.SpawnDamage({0.0F, 0.0F, 0.0F}, 12.0F);

    Afire::SceneRenderParams params{};
    Afire::Camera2D cam{};
    params.viewProjection = cam.ViewProjection(640.0F, 480.0F);
    presenter.AppendDraws(params, 640.0F, 480.0F);

    ASSERT_EQ(params.screenOverlayTexts.GetSize(), 1U);
    EXPECT_EQ(params.screenOverlayTexts[0].text, Afire::Utf8String("12"));
    EXPECT_GT(params.screenOverlayTexts[0].alpha, 0.0F);

    presenter.Advance(2.0F);
    EXPECT_EQ(presenter.ActiveCount(), 0U);
}
