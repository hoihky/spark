#include "spark/scene/serialization/ComponentSnapshotHandlersPhysics2DExtended.hpp"

#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/physics/2d/CharacterController2DComponent.hpp"
#include "spark/ecs/components/physics/2d/DistanceJoint2DComponent.hpp"
#include "spark/ecs/components/physics/2d/HingeJoint2DComponent.hpp"
#include "spark/ecs/components/physics/2d/PhysicsMaterial2DComponent.hpp"
#include "spark/ecs/components/physics/2d/TriggerVolume2DComponent.hpp"
#include "spark/core/UniquePtr.hpp"
#include "spark/scene/core/LayerMask.hpp"
#include "spark/scene/serialization/ComponentSnapshotPayload.hpp"
#include "spark/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "spark/scene/serialization/IComponentSnapshotHandler.hpp"

#include <algorithm>
#include <cstdio>

namespace Spark {

namespace {

template<typename HandlerT>
void RegisterHandler(ComponentSnapshotRegistry& registry) {
    UniquePtr<HandlerT> concrete = MakeUnique<HandlerT>();
    registry.Register(UniquePtr<IComponentSnapshotHandler>(
            static_cast<IComponentSnapshotHandler*>(concrete.Release())));
}

class PhysicsMaterial2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::PhysicsMaterial2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "physics_material_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const PhysicsMaterial2DComponent* material = owner.GetComponent<PhysicsMaterial2DComponent>();
        if (material == nullptr) {
            return false;
        }
        char buf[64]{};
        std::snprintf(buf, sizeof(buf), "%.6f %.6f", material->GetDynamicFriction(), material->GetRestitution());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!ComponentSnapshotPayload::KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float friction = 0.48F;
        float restitution = 0.15F;
        if (std::sscanf(record.payload.CStr(), "%f %f", &friction, &restitution) < 2) {
            return false;
        }
        PhysicsMaterial2DComponent* material = owner.GetComponent<PhysicsMaterial2DComponent>();
        if (material == nullptr) {
            material = owner.AddComponent<PhysicsMaterial2DComponent>();
        }
        material->SetDynamicFriction(friction);
        material->SetRestitution(restitution);
        return true;
    }
};

class DistanceJoint2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::DistanceJoint2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "distance_joint_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const DistanceJoint2DComponent* joint = owner.GetComponent<DistanceJoint2DComponent>();
        if (joint == nullptr) {
            return false;
        }
        Utf8String payload;
        payload.AppendUtf8("v1 ");
        ComponentSnapshotPayload::AppendEntityRef(payload, joint->GetConnectedBody());
        const Vector2& anchorA = joint->GetLocalAnchorA();
        const Vector2& anchorB = joint->GetLocalAnchorB();
        char buf[128]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %.6f %.6f",
                joint->GetRestLength(),
                anchorA.x,
                anchorA.y,
                anchorB.x,
                anchorB.y,
                joint->GetStiffness());
        payload.AppendUtf8(buf);
        out.kind = Utf8String(GetKindTag());
        out.payload = MoveTemp(payload);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& ctx) const override {
        if (!ComponentSnapshotPayload::KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        if (std::strncmp(cursor, "v1 ", 3) != 0) {
            return false;
        }
        cursor += 3;
        std::uint64_t connectedId = 0;
        if (!ComponentSnapshotPayload::ParseEntityRef(cursor, connectedId)) {
            return false;
        }
        float restLength = 1.0F;
        float ax = 0.0F;
        float ay = 0.0F;
        float bx = 0.0F;
        float by = 0.0F;
        float stiffness = 0.55F;
        if (std::sscanf(cursor, "%f %f %f %f %f %f", &restLength, &ax, &ay, &bx, &by, &stiffness) < 6) {
            return false;
        }
        DistanceJoint2DComponent* joint = owner.GetComponent<DistanceJoint2DComponent>();
        if (joint == nullptr) {
            joint = owner.AddComponent<DistanceJoint2DComponent>();
        }
        joint->SetConnectedBody(ComponentSnapshotPayload::ResolveEntityRef(ctx, connectedId));
        joint->SetRestLength(restLength);
        joint->SetLocalAnchorA({ax, ay});
        joint->SetLocalAnchorB({bx, by});
        joint->SetStiffness(stiffness);
        return true;
    }
};

class HingeJoint2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::HingeJoint2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "hinge_joint_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const HingeJoint2DComponent* joint = owner.GetComponent<HingeJoint2DComponent>();
        if (joint == nullptr) {
            return false;
        }
        Utf8String payload;
        payload.AppendUtf8("v1 ");
        ComponentSnapshotPayload::AppendEntityRef(payload, joint->GetConnectedBody());
        const Vector2& anchorA = joint->GetLocalAnchorA();
        const Vector2& anchorB = joint->GetLocalAnchorB();
        char buf[96]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %.6f",
                anchorA.x,
                anchorA.y,
                anchorB.x,
                anchorB.y,
                joint->GetStiffness());
        payload.AppendUtf8(buf);
        out.kind = Utf8String(GetKindTag());
        out.payload = MoveTemp(payload);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& ctx) const override {
        if (!ComponentSnapshotPayload::KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        if (std::strncmp(cursor, "v1 ", 3) != 0) {
            return false;
        }
        cursor += 3;
        std::uint64_t connectedId = 0;
        if (!ComponentSnapshotPayload::ParseEntityRef(cursor, connectedId)) {
            return false;
        }
        float ax = 0.0F;
        float ay = 0.0F;
        float bx = 0.0F;
        float by = 0.0F;
        float stiffness = 0.65F;
        if (std::sscanf(cursor, "%f %f %f %f %f", &ax, &ay, &bx, &by, &stiffness) < 5) {
            return false;
        }
        HingeJoint2DComponent* joint = owner.GetComponent<HingeJoint2DComponent>();
        if (joint == nullptr) {
            joint = owner.AddComponent<HingeJoint2DComponent>();
        }
        joint->SetConnectedBody(ComponentSnapshotPayload::ResolveEntityRef(ctx, connectedId));
        joint->SetLocalAnchorA({ax, ay});
        joint->SetLocalAnchorB({bx, by});
        joint->SetStiffness(stiffness);
        return true;
    }
};

class CharacterController2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::CharacterController2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "character_controller_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const CharacterController2DComponent* cc = owner.GetComponent<CharacterController2DComponent>();
        if (cc == nullptr) {
            return false;
        }
        char buf[192]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %.6f %.6f %.6f %u",
                cc->GetMoveSpeed(),
                cc->GetJumpSpeed(),
                cc->GetCoyoteTimeSeconds(),
                cc->GetJumpBufferSeconds(),
                cc->GetSnapToGroundDistance(),
                cc->GetSlopeLimitDegrees(),
                cc->GetSkinWidth(),
                static_cast<unsigned>(cc->GetMotorMode()));
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!ComponentSnapshotPayload::KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float moveSpeed = 11.0F;
        float jumpSpeed = 13.2F;
        float coyote = 0.12F;
        float jumpBuffer = 0.1F;
        float snap = 0.08F;
        float slope = 50.0F;
        float skin = 0.02F;
        unsigned motor = 0u;
        if (std::sscanf(
                    record.payload.CStr(),
                    "%f %f %f %f %f %f %f %u",
                    &moveSpeed,
                    &jumpSpeed,
                    &coyote,
                    &jumpBuffer,
                    &snap,
                    &slope,
                    &skin,
                    &motor)
            < 7) {
            return false;
        }
        CharacterController2DComponent* cc = owner.GetComponent<CharacterController2DComponent>();
        if (cc == nullptr) {
            cc = owner.AddComponent<CharacterController2DComponent>();
        }
        cc->SetMoveSpeed(moveSpeed);
        cc->SetJumpSpeed(jumpSpeed);
        cc->SetCoyoteTimeSeconds(coyote);
        cc->SetJumpBufferSeconds(jumpBuffer);
        cc->SetSnapToGroundDistance(snap);
        cc->SetSlopeLimitDegrees(slope);
        cc->SetSkinWidth(skin);
        cc->SetMotorMode(static_cast<CharacterController2DMotorMode>(std::min(motor, 1U)));
        return true;
    }
};

class TriggerVolume2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::TriggerVolume2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "trigger_volume_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const TriggerVolume2DComponent* volume = owner.GetComponent<TriggerVolume2DComponent>();
        if (volume == nullptr) {
            return false;
        }
        const Vector2& he = volume->GetHalfExtents();
        const Vector2& o = volume->GetOffset();
        char buf[160]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%u %.6f %.6f %.6f %.6f %.6f %u",
                static_cast<unsigned>(volume->GetShape()),
                he.x,
                he.y,
                volume->GetRadius(),
                o.x,
                o.y,
                volume->GetObjectLayerMask().GetBits());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!ComponentSnapshotPayload::KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        unsigned shape = 0u;
        Vector2 half{0.5F, 0.5F};
        float radius = 0.5F;
        Vector2 offset{Vector2::Zero};
        unsigned layerBits = 0xFFFFFFFFu;
        const int parsed = std::sscanf(
                record.payload.CStr(),
                "%u %f %f %f %f %f %u",
                &shape,
                &half.x,
                &half.y,
                &radius,
                &offset.x,
                &offset.y,
                &layerBits);
        if (parsed < 6) {
            return false;
        }
        TriggerVolume2DComponent* volume = owner.GetComponent<TriggerVolume2DComponent>();
        if (volume == nullptr) {
            volume = owner.AddComponent<TriggerVolume2DComponent>(
                    static_cast<TriggerVolume2DShape>(std::min(shape, 1U)), half, offset);
        }
        volume->SetShape(static_cast<TriggerVolume2DShape>(std::min(shape, 1U)));
        volume->SetHalfExtents(half);
        volume->SetRadius(radius);
        volume->SetOffset(offset);
        if (parsed >= 7) {
            volume->SetObjectLayerMask(LayerMask{layerBits});
        }
        return true;
    }
};

}  // namespace

void RegisterPhysics2DExtendedSnapshotHandlers(ComponentSnapshotRegistry& registry) {
    RegisterHandler<PhysicsMaterial2DSnapshotHandler>(registry);
    RegisterHandler<DistanceJoint2DSnapshotHandler>(registry);
    RegisterHandler<HingeJoint2DSnapshotHandler>(registry);
    RegisterHandler<CharacterController2DSnapshotHandler>(registry);
    RegisterHandler<TriggerVolume2DSnapshotHandler>(registry);
}

}  // namespace Spark
