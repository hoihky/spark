#include <gtest/gtest.h>

#include "afire/ai/AiSubsystem.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/ecs/components/ai/NavMeshAgentComponent.hpp"
#include "afire/ecs/components/input/InputActionMapComponent.hpp"
#include "afire/ecs/components/input/PlayerInputComponent.hpp"
#include "afire/ecs/components/physics/2d/CharacterController2DComponent.hpp"
#include "afire/ecs/components/physics/2d/TriggerVolume2DComponent.hpp"
#include "afire/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/engine/IInput.hpp"
#include "afire/input/InputReplayRingBuffer.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/physics/3d/PhysicsQueries3D.hpp"
#include "afire/scene/core/LayerMask.hpp"
#include "afire/scene/core/Scene.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/query/SceneQuery3D.hpp"
#include "afire/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "afire/scene/serialization/IComponentSnapshotHandler.hpp"
#include "afire/scene/serialization/SceneDocument.hpp"
#include "afire/scene/serialization/SceneSerializer.hpp"

namespace {

class StubInput final : public Afire::IInput {
public:
    [[nodiscard]] bool IsKeyDown(int /*keyCode*/) const override { return false; }
    [[nodiscard]] bool IsKeyPressedThisFrame(int /*keyCode*/) const override { return false; }
    [[nodiscard]] float GetMouseDeltaX() const override { return mouseDx; }
    [[nodiscard]] float GetMouseDeltaY() const override { return mouseDy; }
    [[nodiscard]] bool IsMouseButtonDown(int button) const override {
        return button == 0 && leftDown;
    }

    float mouseDx = 0.0F;
    float mouseDy = 0.0F;
    bool leftDown = false;
};

class DummySnapshotHandler final : public Afire::IComponentSnapshotHandler {
public:
    [[nodiscard]] Afire::ComponentKind GetKind() const noexcept override {
        return Afire::ComponentKind::ScriptSignalListener;
    }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "api_consistency_dummy"; }

    [[nodiscard]] bool TryCapture(
            const Afire::GameObject& /*owner*/,
            const Afire::SceneCaptureContext& /*ctx*/,
            Afire::ComponentRecord& /*out*/) const override {
        return false;
    }

    [[nodiscard]] bool TryRestore(
            Afire::GameObject& /*owner*/,
            const Afire::ComponentRecord& /*record*/,
            Afire::GameWorld& /*world*/,
            const Afire::SceneApplyContext& /*ctx*/) const override {
        return false;
    }
};

}  // namespace

TEST(ApiConsistencyTest, PublicRegisterHandlerAddsCustomHandler) {
    Afire::ComponentSnapshotRegistry registry{};
    const std::size_t before = registry.GetHandlerCount();
    registry.RegisterHandler<DummySnapshotHandler>();
    EXPECT_EQ(registry.GetHandlerCount(), before + 1u);
    EXPECT_NE(registry.FindByTag("api_consistency_dummy"), nullptr);
}

TEST(ApiConsistencyTest, ConsistencyHandlersAreRegisteredInDefault) {
    const Afire::ComponentSnapshotRegistry& registry = Afire::ComponentSnapshotRegistry::Default();
    EXPECT_NE(registry.Find(Afire::ComponentKind::NavMeshAgent), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::CharacterController2D), nullptr);
    EXPECT_NE(registry.Find(Afire::ComponentKind::TriggerVolume2D), nullptr);
}

TEST(ApiConsistencyTest, SceneOverlapSphereFindsMeshObject) {
    Afire::Scene scene{};
    Afire::GameObject* object = scene.GetWorld().Entities().Create();
    auto mesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("api_consistency_cube"));
    *mesh = Afire::Mesh::CreateUnitCube();
    object->AddComponent<Afire::MeshComponent>(mesh, Afire::Vector3{1.0F, 1.0F, 1.0F});

    Afire::Array<Afire::GameObject*> hits{};
    scene.OverlapSphere(Afire::Vector3::Zero, 2.0F, hits, nullptr);
    ASSERT_FALSE(hits.IsEmpty());
    EXPECT_EQ(hits[0], object);
}

TEST(ApiConsistencyTest, TriggerVolume3DObjectLayerMaskRoundTrip) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.Entities().Create();
    auto* volume = object->AddComponent<Afire::TriggerVolume3DComponent>();
    volume->SetObjectLayerMask(Afire::LayerMask::FromLayer(3));
    volume->SetCategoryBits(2u);
    volume->SetMaskBits(4u);

    Afire::SceneSerializer serializer{};
    Afire::SceneCaptureContext captureCtx{};
    const Afire::SceneDocument document = serializer.Capture(
            world,
            captureCtx,
            [](const Afire::GameObject*) { return true; });

    Afire::GameWorld restored{};
    Afire::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = ".";
    Afire::SceneDeserializer deserializer{};
    ASSERT_TRUE(deserializer.Apply(document, restored, applyCtx));

    Afire::GameObject* restoredObject = nullptr;
    restored.Entities().ForEach([&](Afire::GameObject* candidate) {
        if (candidate != nullptr && candidate->GetComponent<Afire::TriggerVolume3DComponent>() != nullptr) {
            restoredObject = candidate;
        }
    });
    ASSERT_NE(restoredObject, nullptr);
    const auto* restoredVolume = restoredObject->GetComponent<Afire::TriggerVolume3DComponent>();
    ASSERT_NE(restoredVolume, nullptr);
    EXPECT_TRUE(restoredVolume->GetObjectLayerMask().Contains(3));
    EXPECT_EQ(restoredVolume->GetCategoryBits(), 2u);
    EXPECT_EQ(restoredVolume->GetMaskBits(), 4u);
}

TEST(ApiConsistencyTest, AiFixedStepEnableDisable) {
    Afire::AiSubsystem::DisableFixedStep();
    EXPECT_FALSE(Afire::AiSubsystem::IsFixedStepEnabled());
    Afire::AiSubsystem::EnableFixedStep(1.0F / 30.0F, 4);
    EXPECT_TRUE(Afire::AiSubsystem::IsFixedStepEnabled());
    EXPECT_NEAR(Afire::AiSubsystem::GetFixedTimestepSeconds(), 1.0F / 30.0F, 1.0e-6F);
    Afire::AiSubsystem::DisableFixedStep();
    EXPECT_FALSE(Afire::AiSubsystem::IsFixedStepEnabled());
}

TEST(ApiConsistencyTest, InputReplayRingBufferCaptureAndRestore) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.Entities().Create();
    object->AddComponent<Afire::InputActionMapComponent>();
    auto* playerInput = object->AddComponent<Afire::PlayerInputComponent>();
    ASSERT_NE(playerInput, nullptr);

    StubInput input{};
    input.mouseDx = -2.0F;
    input.mouseDy = 3.0F;
    input.leftDown = true;

    Afire::InputReplayRingBuffer ring{};
    ring.SetCapacity(8);
    ring.CaptureFrame(world, input, 11u);

    Afire::SimulationInputTick tick{};
    ASSERT_TRUE(ring.TryGetFrameFromLatest(0, tick));
    EXPECT_EQ(tick.tickIndex, 11u);
    EXPECT_FLOAT_EQ(tick.mouseDeltaX, -2.0F);
    EXPECT_FLOAT_EQ(tick.mouseDeltaY, 3.0F);
    EXPECT_TRUE(tick.mouseLeftDown);
    EXPECT_TRUE(ring.RestoreFrame(0, world, &tick));
    (void)playerInput;
}

TEST(ApiConsistencyTest, SimulationInputDomainRecordsTicks) {
    Afire::GameWorld world{};
    Afire::GameObject* object = world.Entities().Create();
    object->AddComponent<Afire::InputActionMapComponent>();
    object->AddComponent<Afire::PlayerInputComponent>();

    StubInput input{};
    input.mouseDx = 1.5F;
    input.leftDown = true;

    Afire::SimulationInputDomain domain{};
    domain.SetRecordingEnabled(true);
    domain.OnLiveStepFinished(world, input);
    domain.OnLiveStepFinished(world, input);
    EXPECT_EQ(domain.GetReplayBuffer().GetRecordedFrameCount(), 2u);
    EXPECT_EQ(domain.GetTickIndex(), 2u);

    Afire::SimulationInputTick tick{};
    ASSERT_TRUE(domain.PlaybackFrameFromLatest(0, world, &tick));
    EXPECT_FLOAT_EQ(tick.mouseDeltaX, 1.5F);
    EXPECT_TRUE(tick.mouseLeftDown);
}
