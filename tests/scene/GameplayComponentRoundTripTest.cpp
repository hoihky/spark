#include <gtest/gtest.h>

#include "afire/core/HashMap.hpp"
#include "afire/ecs/components/ai/AiAgentComponent.hpp"
#include "afire/ecs/components/ai/PerceptionSensorComponent.hpp"
#include "afire/ecs/components/animation/AnimationEventReceiverComponent.hpp"
#include "afire/ecs/components/animation/AttachmentSocketComponent.hpp"
#include "afire/ecs/components/animation/Character3DAnimFsmComponent.hpp"
#include "afire/ecs/components/physics/2d/BoxCollider2DComponent.hpp"
#include "afire/ecs/components/physics/2d/DistanceJoint2DComponent.hpp"
#include "afire/ecs/components/physics/2d/HingeJoint2DComponent.hpp"
#include "afire/ecs/components/physics/2d/PhysicsMaterial2DComponent.hpp"
#include "afire/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "afire/ecs/components/physics/2d/TilemapCollider2DComponent.hpp"
#include "afire/ecs/components/rendering/TilemapComponent.hpp"
#include "afire/ecs/components/tilemap/TilemapGameplayGridComponent.hpp"
#include "afire/ecs/components/ui/UiCanvasComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "afire/scene/serialization/IComponentSnapshotHandler.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"
#include "afire/scene/texture/Texture2D.hpp"
#include "afire/scene/tilemap/Tileset.hpp"
#include "afire/ui/afire/controls/AfireControls.hpp"
#include "afire/ui/afire/AfireUiControlsFactory.hpp"

namespace {

void RoundTripComponent(
        Afire::GameObject& source,
        Afire::GameObject& restored,
        const Afire::ComponentKind kind) {
    const Afire::IComponentSnapshotHandler* handler = Afire::ComponentSnapshotRegistry::Default().Find(kind);
    ASSERT_NE(handler, nullptr);
    Afire::SceneCaptureContext captureCtx{};
    Afire::ComponentRecord captured{};
    ASSERT_TRUE(handler->TryCapture(source, captureCtx, captured));

    Afire::GameWorld restoreWorld{};
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = "assets";
    applyCtx.assetLoader = &restoreWorld.Assets().Loader();
    ASSERT_TRUE(handler->TryRestore(restored, captured, restoreWorld, applyCtx));
}

}  // namespace

TEST(GameplayComponentRoundTripTest, Rigidbody2DAndCollidersRoundTrip) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();

    Afire::Rigidbody2DComponent* rb = source->AddComponent<Afire::Rigidbody2DComponent>();
    rb->SetBodyType(Afire::RigidbodyBodyType2D::Dynamic);
    rb->SetGravityScale(0.5F);
    rb->SetVelocity({1.2F, -0.4F});

    Afire::BoxCollider2DComponent* box = source->AddComponent<Afire::BoxCollider2DComponent>();
    box->SetHalfExtents({0.8F, 0.4F});
    box->SetOffset({0.1F, 0.2F});
    box->SetCategoryBits(0x2);
    box->SetMaskBits(0x4);
    box->SetIsTrigger(true);

    RoundTripComponent(*source, *restored, Afire::ComponentKind::Rigidbody2D);
    RoundTripComponent(*source, *restored, Afire::ComponentKind::BoxCollider2D);

    const Afire::Rigidbody2DComponent* restoredRb = restored->GetComponent<Afire::Rigidbody2DComponent>();
    ASSERT_NE(restoredRb, nullptr);
    EXPECT_EQ(restoredRb->GetBodyType(), Afire::RigidbodyBodyType2D::Dynamic);
    EXPECT_FLOAT_EQ(restoredRb->GetGravityScale(), 0.5F);
    EXPECT_FLOAT_EQ(restoredRb->GetVelocity().x, 1.2F);

    const Afire::BoxCollider2DComponent* restoredBox = restored->GetComponent<Afire::BoxCollider2DComponent>();
    ASSERT_NE(restoredBox, nullptr);
    EXPECT_FLOAT_EQ(restoredBox->GetHalfExtents().x, 0.8F);
    EXPECT_EQ(restoredBox->GetCategoryBits(), 0x2);
    EXPECT_TRUE(restoredBox->GetIsTrigger());
}

TEST(GameplayComponentRoundTripTest, Physics2DExtendedRoundTrip) {
    Afire::GameWorld world{};
    Afire::GameObject* bodyA = world.CreateGameObject();
    Afire::GameObject* bodyB = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();

    Afire::PhysicsMaterial2DComponent* material = bodyA->AddComponent<Afire::PhysicsMaterial2DComponent>();
    material->SetDynamicFriction(0.25F);
    material->SetRestitution(0.75F);

    Afire::DistanceJoint2DComponent* distance = bodyA->AddComponent<Afire::DistanceJoint2DComponent>();
    distance->SetConnectedBody(bodyB);
    distance->SetRestLength(3.5F);
    distance->SetLocalAnchorA({0.2F, 0.0F});
    distance->SetLocalAnchorB({-0.3F, 0.1F});
    distance->SetStiffness(0.9F);

    Afire::HingeJoint2DComponent* hinge = bodyB->AddComponent<Afire::HingeJoint2DComponent>();
    hinge->SetConnectedBody(bodyA);
    hinge->SetLocalAnchorA({0.0F, 1.0F});
    hinge->SetLocalAnchorB({0.0F, -1.0F});
    hinge->SetStiffness(0.4F);

    RoundTripComponent(*bodyA, *restored, Afire::ComponentKind::PhysicsMaterial2D);

    Afire::HashMap<std::uint64_t, Afire::GameObject*> lookup{};
    lookup.Add(bodyA->GetId(), bodyA);
    lookup.Add(bodyB->GetId(), bodyB);
    Afire::GameObject* restoredDistance = world.CreateGameObject();
    Afire::GameObject* restoredHinge = world.CreateGameObject();

    const Afire::IComponentSnapshotHandler* distanceHandler =
            Afire::ComponentSnapshotRegistry::Default().Find(Afire::ComponentKind::DistanceJoint2D);
    const Afire::IComponentSnapshotHandler* hingeHandler =
            Afire::ComponentSnapshotRegistry::Default().Find(Afire::ComponentKind::HingeJoint2D);
    ASSERT_NE(distanceHandler, nullptr);
    ASSERT_NE(hingeHandler, nullptr);

    Afire::ComponentRecord distanceRecord{};
    Afire::ComponentRecord hingeRecord{};
    ASSERT_TRUE(distanceHandler->TryCapture(*bodyA, {}, distanceRecord));
    ASSERT_TRUE(hingeHandler->TryCapture(*bodyB, {}, hingeRecord));

    Afire::SceneApplyContext applyCtx{};
    applyCtx.entityLookup = &lookup;
    ASSERT_TRUE(distanceHandler->TryRestore(*restoredDistance, distanceRecord, world, applyCtx));
    ASSERT_TRUE(hingeHandler->TryRestore(*restoredHinge, hingeRecord, world, applyCtx));

    const Afire::PhysicsMaterial2DComponent* restoredMaterial = restored->GetComponent<Afire::PhysicsMaterial2DComponent>();
    ASSERT_NE(restoredMaterial, nullptr);
    EXPECT_FLOAT_EQ(restoredMaterial->GetDynamicFriction(), 0.25F);

    const Afire::DistanceJoint2DComponent* restoredDistanceJoint =
            restoredDistance->GetComponent<Afire::DistanceJoint2DComponent>();
    ASSERT_NE(restoredDistanceJoint, nullptr);
    EXPECT_EQ(restoredDistanceJoint->GetConnectedBody(), bodyB);
    EXPECT_FLOAT_EQ(restoredDistanceJoint->GetRestLength(), 3.5F);

    const Afire::HingeJoint2DComponent* restoredHingeJoint = restoredHinge->GetComponent<Afire::HingeJoint2DComponent>();
    ASSERT_NE(restoredHingeJoint, nullptr);
    EXPECT_EQ(restoredHingeJoint->GetConnectedBody(), bodyA);
}

TEST(GameplayComponentRoundTripTest, TilemapStackRoundTrip) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();

    Afire::Texture2D placeholder{};
    placeholder.GetName() = Afire::Utf8String("tests/tilemap_atlas");
    const Afire::SharedPtr<Afire::Texture2D> atlas =
            world.Assets().RegisterTexture(Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(placeholder)), "tests/tilemap_atlas");

    Afire::TilemapComponent* tilemap = source->AddComponent<Afire::TilemapComponent>(
            Afire::MakeShared<Afire::Tileset>(atlas, 8U, 8U), 4U, 4U, 1.0F, 0);
    tilemap->SetTile(0U, 1U, 2U, 3U);
    tilemap->SetTile(0U, 2U, 3U, 5U);
    source->AddComponent<Afire::TilemapCollider2DComponent>()->SetCategoryBits(0x8);
    Afire::TilemapGameplayGridComponent* grid = source->AddComponent<Afire::TilemapGameplayGridComponent>();
    grid->SetWalkRule(Afire::TilemapGameplayWalkRule::OccupiedWalkable);
    grid->SetAutoRebake(true);

    RoundTripComponent(*source, *restored, Afire::ComponentKind::Tilemap);
    RoundTripComponent(*source, *restored, Afire::ComponentKind::TilemapCollider2D);
    RoundTripComponent(*source, *restored, Afire::ComponentKind::TilemapGameplayGrid);

    const Afire::TilemapComponent* restoredTilemap = restored->GetComponent<Afire::TilemapComponent>();
    ASSERT_NE(restoredTilemap, nullptr);
    EXPECT_EQ(restoredTilemap->GetMapWidth(), 4U);
    EXPECT_EQ(restoredTilemap->GetTileCell(0U, 1U, 2U).tileId, 3U);
    EXPECT_EQ(restoredTilemap->GetTileCell(0U, 2U, 3U).tileId, 5U);

    const Afire::TilemapCollider2DComponent* restoredCollider = restored->GetComponent<Afire::TilemapCollider2DComponent>();
    ASSERT_NE(restoredCollider, nullptr);
    EXPECT_EQ(restoredCollider->GetCategoryBits(), 0x8);

    const Afire::TilemapGameplayGridComponent* restoredGrid = restored->GetComponent<Afire::TilemapGameplayGridComponent>();
    ASSERT_NE(restoredGrid, nullptr);
    EXPECT_EQ(restoredGrid->GetWalkRule(), Afire::TilemapGameplayWalkRule::OccupiedWalkable);
    EXPECT_TRUE(restoredGrid->GetAutoRebake());
}

TEST(GameplayComponentRoundTripTest, UiCanvasWidgetTreeRoundTrip) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();

    Afire::UiCanvasComponent* canvas = source->AddComponent<Afire::UiCanvasComponent>();
    canvas->SetSortOrder(12);
    canvas->SetModalInputCapture(true);
    Afire::Ui::AfireUiControlsFactory factory{};
    Afire::Ui::PanelDesc panelDesc{};
    panelDesc.id = Afire::Utf8String("root_panel");
    panelDesc.title = Afire::Utf8String("HUD");
    panelDesc.width = 320.0F;
    panelDesc.height = 180.0F;
    Afire::UniquePtr<Afire::Ui::IPanel> panel = factory.CreatePanel(panelDesc);
    Afire::Ui::ButtonDesc buttonDesc{};
    buttonDesc.id = Afire::Utf8String("play_btn");
    buttonDesc.label = Afire::Utf8String("Play");
    panel->AddChild(Afire::UniquePtr<Afire::Ui::IUiElement>(
            static_cast<Afire::Ui::IUiElement*>(factory.CreateButton(buttonDesc).Release())));
    canvas->AdoptRoot(Afire::UniquePtr<Afire::Ui::IUiElement>(
            static_cast<Afire::Ui::IUiElement*>(panel.Release())));

    RoundTripComponent(*source, *restored, Afire::ComponentKind::UiCanvas);

    const Afire::UiCanvasComponent* restoredCanvas = restored->GetComponent<Afire::UiCanvasComponent>();
    ASSERT_NE(restoredCanvas, nullptr);
    EXPECT_EQ(restoredCanvas->GetSortOrder(), 12);
    EXPECT_TRUE(restoredCanvas->GetModalInputCapture());
    ASSERT_NE(restoredCanvas->GetRoot(), nullptr);
    const Afire::Ui::AfirePanel* restoredPanel =
            dynamic_cast<const Afire::Ui::AfirePanel*>(restoredCanvas->GetRoot());
    ASSERT_NE(restoredPanel, nullptr);
    EXPECT_STREQ(restoredPanel->ExportDesc().title.CStr(), "HUD");
    ASSERT_EQ(restoredPanel->GetChildren().GetSize(), 1U);
    const Afire::Ui::IButton* restoredButton =
            dynamic_cast<const Afire::Ui::IButton*>(restoredPanel->GetChildren()[0].Get());
    ASSERT_NE(restoredButton, nullptr);
    EXPECT_STREQ(restoredButton->GetLabel().CStr(), "Play");
}

TEST(GameplayComponentRoundTripTest, AiAndAnimationRoundTrip) {
    Afire::GameWorld world{};
    Afire::GameObject* source = world.CreateGameObject();
    Afire::GameObject* restored = world.CreateGameObject();

    Afire::AiAgentComponent* agent = source->AddComponent<Afire::AiAgentComponent>();
    agent->SetEnabled(true);
    agent->SetMaxSpeed(6.5F);
    agent->SetSteeringPlane(Afire::AiSteeringPlane::XyRigidbody2D);
    agent->SetGoapEnabled(true);
    agent->SetGoapWorldBits(0xABCDULL);
    agent->SetGoapGoal(0x0F, 0x05);
    Afire::GoapActionSpec action{};
    action.preMask = 0x1;
    action.preValue = 0x1;
    action.effectSetMask = 0x2;
    action.cost = 2.5F;
    action.nameId = 7;
    agent->GetGoapActions().PushBack(action);

    Afire::PerceptionSensorComponent* sensor = source->AddComponent<Afire::PerceptionSensorComponent>();
    sensor->SetSightRadius(18.0F);
    sensor->SetHearingRadius(9.0F);
    sensor->SetSightFovDegrees(95.0F);
    sensor->SetTargetCategoryMask(0x3);

    Afire::Character3DAnimFsmComponent* fsm = source->AddComponent<Afire::Character3DAnimFsmComponent>();
    fsm->SetLocomotionClips(0, 1, 2);
    fsm->SetCombatClips(4, 5, 6, 7);
    fsm->SetWalkSpeedThreshold(0.5F);
    fsm->SetRunSpeedThreshold(2.8F);
    fsm->SetCrossfadeDuration(0.25F);
    fsm->SetLocomotionBlendEnabled(true);
    fsm->SetCombatBlackboardIntSlot(13);
    fsm->SetManualClip(3, Afire::AnimLoopMode::Once);

    Afire::AttachmentSocketComponent* socket = source->AddComponent<Afire::AttachmentSocketComponent>();
    socket->SetJointIndex(2);
    socket->SetLocalOffset({0.0F, 0.15F, 0.2F});
    socket->SetEnabled(false);

    Afire::AnimationEventReceiverComponent* events = source->AddComponent<Afire::AnimationEventReceiverComponent>();
    events->AddMarker(1, 0.5F, "footstep");

    RoundTripComponent(*source, *restored, Afire::ComponentKind::AiAgent);
    RoundTripComponent(*source, *restored, Afire::ComponentKind::PerceptionSensor);
    RoundTripComponent(*source, *restored, Afire::ComponentKind::Character3DAnimFsm);
    RoundTripComponent(*source, *restored, Afire::ComponentKind::AttachmentSocket);
    RoundTripComponent(*source, *restored, Afire::ComponentKind::AnimationEventReceiver);

    const Afire::AiAgentComponent* restoredAgent = restored->GetComponent<Afire::AiAgentComponent>();
    ASSERT_NE(restoredAgent, nullptr);
    EXPECT_FLOAT_EQ(restoredAgent->GetMaxSpeed(), 6.5F);
    EXPECT_EQ(restoredAgent->GetGoapActions().GetSize(), 1U);
    EXPECT_FLOAT_EQ(restoredAgent->GetGoapActions()[0].cost, 2.5F);

    const Afire::PerceptionSensorComponent* restoredSensor = restored->GetComponent<Afire::PerceptionSensorComponent>();
    ASSERT_NE(restoredSensor, nullptr);
    EXPECT_FLOAT_EQ(restoredSensor->GetSightRadius(), 18.0F);
    EXPECT_EQ(restoredSensor->GetTargetCategoryMask(), 0x3);

    const Afire::Character3DAnimFsmComponent* restoredFsm = restored->GetComponent<Afire::Character3DAnimFsmComponent>();
    ASSERT_NE(restoredFsm, nullptr);
    EXPECT_EQ(restoredFsm->GetRunClipIndex(), 2U);
    EXPECT_EQ(restoredFsm->GetAttackClipIndex(), 4U);
    EXPECT_EQ(restoredFsm->GetHurtClipIndex(), 5U);
    EXPECT_EQ(restoredFsm->GetStaggerClipIndex(), 6U);
    EXPECT_EQ(restoredFsm->GetDeathClipIndex(), 7U);
    EXPECT_TRUE(restoredFsm->IsLocomotionBlendEnabled());
    EXPECT_EQ(restoredFsm->GetCombatBlackboardIntSlot(), 13U);
    EXPECT_TRUE(restoredFsm->IsManualClipActive());
    EXPECT_EQ(restoredFsm->GetManualClipIndex(), 3U);

    const Afire::AttachmentSocketComponent* restoredSocket = restored->GetComponent<Afire::AttachmentSocketComponent>();
    ASSERT_NE(restoredSocket, nullptr);
    EXPECT_EQ(restoredSocket->GetJointIndex(), 2U);
    EXPECT_FALSE(restoredSocket->IsEnabled());

    const Afire::AnimationEventReceiverComponent* restoredEvents =
            restored->GetComponent<Afire::AnimationEventReceiverComponent>();
    ASSERT_NE(restoredEvents, nullptr);
    ASSERT_EQ(restoredEvents->GetMarkers().GetSize(), 1U);
    EXPECT_STREQ(restoredEvents->GetMarkers()[0].eventName.CStr(), "footstep");
}

TEST(GameplayComponentRoundTripTest, SceneSerializerCapturesGameplayComponents) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.CreateGameObject();
    object->AddComponent<Afire::Rigidbody2DComponent>();
    object->AddComponent<Afire::PerceptionSensorComponent>();

    Afire::SceneSerializer serializer{};
    Afire::SceneCaptureContext captureCtx{};
    Afire::SceneDocument document = serializer.Capture(world, captureCtx, {});
    bool foundRigidbody = false;
    bool foundPerception = false;
    for (std::size_t ei = 0; ei < document.entities.GetSize(); ++ei) {
        for (std::size_t ci = 0; ci < document.entities[ei].components.GetSize(); ++ci) {
            if (document.entities[ei].components[ci].kind == Afire::Utf8String("rigidbody_2d")) {
                foundRigidbody = true;
            }
            if (document.entities[ei].components[ci].kind == Afire::Utf8String("perception_sensor")) {
                foundPerception = true;
            }
        }
    }
    EXPECT_TRUE(foundRigidbody);
    EXPECT_TRUE(foundPerception);
}
