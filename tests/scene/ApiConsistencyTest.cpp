#include <gtest/gtest.h>

#include "spark/ai/AiSubsystem.hpp"
#include "spark/core/SharedPtr.hpp"
#include "spark/ecs/components/ai/NavMeshAgentComponent.hpp"
#include "spark/ecs/components/input/InputActionMapComponent.hpp"
#include "spark/ecs/components/input/PlayerInputComponent.hpp"
#include "spark/ecs/components/physics/2d/CharacterController2DComponent.hpp"
#include "spark/ecs/components/physics/2d/TriggerVolume2DComponent.hpp"
#include "spark/ecs/components/physics/3d/TriggerVolume3DComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/engine/IInput.hpp"
#include "spark/input/InputReplayRingBuffer.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/physics/3d/PhysicsQueries3D.hpp"
#include "spark/scene/core/LayerMask.hpp"
#include "spark/scene/core/Scene.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/scene/query/SceneQuery3D.hpp"
#include "spark/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "spark/scene/serialization/IComponentSnapshotHandler.hpp"
#include "spark/scene/serialization/SceneDocument.hpp"
#include "spark/scene/serialization/SceneSerializer.hpp"

namespace {

class StubInput final : public Spark::IInput {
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

class DummySnapshotHandler final : public Spark::IComponentSnapshotHandler {
public:
    [[nodiscard]] Spark::ComponentKind GetKind() const noexcept override {
        return Spark::ComponentKind::ScriptSignalListener;
    }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "api_consistency_dummy"; }

    [[nodiscard]] bool TryCapture(
            const Spark::GameObject& /*owner*/,
            const Spark::SceneCaptureContext& /*ctx*/,
            Spark::ComponentRecord& /*out*/) const override {
        return false;
    }

    [[nodiscard]] bool TryRestore(
            Spark::GameObject& /*owner*/,
            const Spark::ComponentRecord& /*record*/,
            Spark::GameWorld& /*world*/,
            const Spark::SceneApplyContext& /*ctx*/) const override {
        return false;
    }
};

}  // namespace

TEST(ApiConsistencyTest, PublicRegisterHandlerAddsCustomHandler) {
    Spark::ComponentSnapshotRegistry registry{};
    const std::size_t before = registry.GetHandlerCount();
    registry.RegisterHandler<DummySnapshotHandler>();
    EXPECT_EQ(registry.GetHandlerCount(), before + 1u);
    EXPECT_NE(registry.FindByTag("api_consistency_dummy"), nullptr);
}

TEST(ApiConsistencyTest, ConsistencyHandlersAreRegisteredInDefault) {
    const Spark::ComponentSnapshotRegistry& registry = Spark::ComponentSnapshotRegistry::Default();
    EXPECT_NE(registry.Find(Spark::ComponentKind::NavMeshAgent), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::CharacterController2D), nullptr);
    EXPECT_NE(registry.Find(Spark::ComponentKind::TriggerVolume2D), nullptr);
}

TEST(ApiConsistencyTest, SceneOverlapSphereFindsMeshObject) {
    Spark::Scene scene{};
    Spark::GameObject* object = scene.GetWorld().Entities().Create();
    auto mesh = Spark::MakeShared<Spark::Mesh>(Spark::Utf8String("api_consistency_cube"));
    *mesh = Spark::Mesh::CreateUnitCube();
    object->AddComponent<Spark::MeshComponent>(mesh, Spark::Vector3{1.0F, 1.0F, 1.0F});

    Spark::Array<Spark::GameObject*> hits{};
    scene.OverlapSphere(Spark::Vector3::Zero, 2.0F, hits, nullptr);
    ASSERT_FALSE(hits.IsEmpty());
    EXPECT_EQ(hits[0], object);
}

TEST(ApiConsistencyTest, TriggerVolume3DObjectLayerMaskRoundTrip) {
    Spark::GameWorld world{};
    Spark::GameObject* object = world.Entities().Create();
    auto* volume = object->AddComponent<Spark::TriggerVolume3DComponent>();
    volume->SetObjectLayerMask(Spark::LayerMask::FromLayer(3));
    volume->SetCategoryBits(2u);
    volume->SetMaskBits(4u);

    Spark::SceneSerializer serializer{};
    Spark::SceneCaptureContext captureCtx{};
    const Spark::SceneDocument document = serializer.Capture(
            world,
            captureCtx,
            [](const Spark::GameObject*) { return true; });

    Spark::GameWorld restored{};
    Spark::SceneApplyContext applyCtx{};
    applyCtx.assetsRoot = ".";
    Spark::SceneDeserializer deserializer{};
    ASSERT_TRUE(deserializer.Apply(document, restored, applyCtx));

    Spark::GameObject* restoredObject = nullptr;
    restored.Entities().ForEach([&](Spark::GameObject* candidate) {
        if (candidate != nullptr && candidate->GetComponent<Spark::TriggerVolume3DComponent>() != nullptr) {
            restoredObject = candidate;
        }
    });
    ASSERT_NE(restoredObject, nullptr);
    const auto* restoredVolume = restoredObject->GetComponent<Spark::TriggerVolume3DComponent>();
    ASSERT_NE(restoredVolume, nullptr);
    EXPECT_TRUE(restoredVolume->GetObjectLayerMask().Contains(3));
    EXPECT_EQ(restoredVolume->GetCategoryBits(), 2u);
    EXPECT_EQ(restoredVolume->GetMaskBits(), 4u);
}

TEST(ApiConsistencyTest, AiFixedStepEnableDisable) {
    Spark::AiSubsystem::DisableFixedStep();
    EXPECT_FALSE(Spark::AiSubsystem::IsFixedStepEnabled());
    Spark::AiSubsystem::EnableFixedStep(1.0F / 30.0F, 4);
    EXPECT_TRUE(Spark::AiSubsystem::IsFixedStepEnabled());
    EXPECT_NEAR(Spark::AiSubsystem::GetFixedTimestepSeconds(), 1.0F / 30.0F, 1.0e-6F);
    Spark::AiSubsystem::DisableFixedStep();
    EXPECT_FALSE(Spark::AiSubsystem::IsFixedStepEnabled());
}

TEST(ApiConsistencyTest, InputReplayRingBufferCaptureAndRestore) {
    Spark::GameWorld world{};
    Spark::GameObject* object = world.Entities().Create();
    object->AddComponent<Spark::InputActionMapComponent>();
    auto* playerInput = object->AddComponent<Spark::PlayerInputComponent>();
    ASSERT_NE(playerInput, nullptr);

    StubInput input{};
    input.mouseDx = -2.0F;
    input.mouseDy = 3.0F;
    input.leftDown = true;

    Spark::InputReplayRingBuffer ring{};
    ring.SetCapacity(8);
    ring.CaptureFrame(world, input, 11u);

    Spark::SimulationInputTick tick{};
    ASSERT_TRUE(ring.TryGetFrameFromLatest(0, tick));
    EXPECT_EQ(tick.tickIndex, 11u);
    EXPECT_FLOAT_EQ(tick.mouseDeltaX, -2.0F);
    EXPECT_FLOAT_EQ(tick.mouseDeltaY, 3.0F);
    EXPECT_TRUE(tick.mouseLeftDown);
    EXPECT_TRUE(ring.RestoreFrame(0, world, &tick));
    (void)playerInput;
}

TEST(ApiConsistencyTest, SimulationInputDomainRecordsTicks) {
    Spark::GameWorld world{};
    Spark::GameObject* object = world.Entities().Create();
    object->AddComponent<Spark::InputActionMapComponent>();
    object->AddComponent<Spark::PlayerInputComponent>();

    StubInput input{};
    input.mouseDx = 1.5F;
    input.leftDown = true;

    Spark::SimulationInputDomain domain{};
    domain.SetRecordingEnabled(true);
    domain.OnLiveStepFinished(world, input);
    domain.OnLiveStepFinished(world, input);
    EXPECT_EQ(domain.GetReplayBuffer().GetRecordedFrameCount(), 2u);
    EXPECT_EQ(domain.GetTickIndex(), 2u);

    Spark::SimulationInputTick tick{};
    ASSERT_TRUE(domain.PlaybackFrameFromLatest(0, world, &tick));
    EXPECT_FLOAT_EQ(tick.mouseDeltaX, 1.5F);
    EXPECT_TRUE(tick.mouseLeftDown);
}
