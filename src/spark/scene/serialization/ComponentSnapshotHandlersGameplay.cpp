#include "spark/scene/serialization/ComponentSnapshotHandlersGameplay.hpp"

#include "spark/animation/AnimLoopMode.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/ecs/components/ai/AiAgentComponent.hpp"
#include "spark/ecs/components/ai/NavMeshAgentComponent.hpp"
#include "spark/ecs/components/ai/PerceptionSensorComponent.hpp"
#include "spark/ecs/components/animation/AnimationEventReceiverComponent.hpp"
#include "spark/ecs/components/animation/AnimationEventVfxComponent.hpp"
#include "spark/ecs/components/animation/AttachmentSocketComponent.hpp"
#include "spark/ecs/components/animation/Character3DAnimFsmComponent.hpp"
#include "spark/ecs/components/audio/AudioListenerComponent.hpp"
#include "spark/ecs/components/camera/CameraFollow3DComponent.hpp"
#include "spark/ecs/components/camera/SpringArm3DComponent.hpp"
#include "spark/ecs/components/gameplay/AmmoGrant3DComponent.hpp"
#include "spark/ecs/components/gameplay/CombatHurtFlash3DComponent.hpp"
#include "spark/ecs/components/gameplay/DamageZone2DComponent.hpp"
#include "spark/ecs/components/gameplay/DamageZone3DComponent.hpp"
#include "spark/ecs/components/gameplay/Usable3DComponent.hpp"
#include "spark/ecs/components/gameplay/WeaponLoadout3DComponent.hpp"
#include "spark/ecs/components/gameplay/WeaponPickup3DComponent.hpp"
#include "spark/ecs/components/physics/3d/Projectile3DComponent.hpp"
#include "spark/ecs/components/world/EnemySpawnPoint3DComponent.hpp"
#include "spark/ecs/components/world/ObjectiveMarkerComponent.hpp"
#include "spark/ecs/components/gameplay/HitscanWeapon3DComponent.hpp"
#include "spark/ecs/components/gameplay/ShootingTarget3DComponent.hpp"
#include "spark/ecs/components/gameplay/DamageableComponent.hpp"
#include "spark/ecs/components/gameplay/GameplayTeamComponent.hpp"
#include "spark/ecs/components/gameplay/InteractableComponent.hpp"
#include "spark/ecs/components/gameplay/PickupComponent.hpp"
#include "spark/ecs/components/physics/3d/Hurtbox3DComponent.hpp"
#include "spark/ecs/components/physics/3d/PhysicsLayer3DComponent.hpp"
#include "spark/ecs/components/world/CheckpointVolume3DComponent.hpp"
#include "spark/ecs/components/world/EncounterMarkerComponent.hpp"
#include "spark/ecs/components/world/LastCheckpoint3DComponent.hpp"
#include "spark/ecs/components/world/LevelPortalComponent.hpp"
#include "spark/ecs/components/world/LevelPresentationComponent.hpp"
#include "spark/ecs/components/world/SpawnPoint2DComponent.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"
#include "spark/ecs/components/physics/2d/BoxCollider2DComponent.hpp"
#include "spark/ecs/components/physics/2d/CircleCollider2DComponent.hpp"
#include "spark/ecs/components/physics/2d/Rigidbody2DComponent.hpp"
#include "spark/ecs/components/rendering/BillboardComponent.hpp"
#include "spark/ecs/components/rendering/DecalProjectorComponent.hpp"
#include "spark/ecs/components/tilemap/TilemapMapSourceComponent.hpp"
#include "spark/ecs/components/world/SpawnPointComponent.hpp"
#include "spark/core/UniquePtr.hpp"
#include "spark/scene/serialization/ComponentSnapshotPayload.hpp"
#include "spark/scene/serialization/ComponentSnapshotRegistry.hpp"
#include "spark/scene/serialization/IComponentSnapshotHandler.hpp"

#include <cstdio>
#include <cstring>

namespace Spark {

namespace {

bool KindTagEquals(const Utf8String& kind, const char* tag) noexcept {
    return tag != nullptr && std::strcmp(kind.CStr(), tag) == 0;
}

bool ParseLeadingQuotedString(const char*& cursor, char* out, std::size_t outCap) noexcept {
    if (outCap == 0) {
        return false;
    }
    while (*cursor == ' ' || *cursor == '\t') {
        ++cursor;
    }
    if (*cursor != '"') {
        return false;
    }
    ++cursor;
    std::size_t n = 0;
    while (*cursor != '\0' && *cursor != '"') {
        if (*cursor == '\\' && cursor[1] == '"') {
            if (n + 1 < outCap) {
                out[n++] = '"';
            }
            cursor += 2;
            continue;
        }
        if (n + 1 < outCap) {
            out[n++] = *cursor;
        }
        ++cursor;
    }
    if (*cursor != '"') {
        return false;
    }
    ++cursor;
    out[n] = '\0';
    return true;
}

template<typename HandlerT>
void RegisterHandler(ComponentSnapshotRegistry& registry) {
    UniquePtr<HandlerT> concrete = MakeUnique<HandlerT>();
    registry.Register(UniquePtr<IComponentSnapshotHandler>(
            static_cast<IComponentSnapshotHandler*>(concrete.Release())));
}

class SpawnPointSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::SpawnPoint; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "spawn_point"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const SpawnPointComponent* sp = owner.GetComponent<SpawnPointComponent>();
        if (sp == nullptr) {
            return false;
        }
        char buf[512]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" \"%s\"",
                sp->GetSpawnName().CStr(),
                sp->GetDefaultPrefabPath().CStr());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char name[256]{};
        char prefab[256]{};
        if (!ParseLeadingQuotedString(cursor, name, sizeof(name))) {
            return false;
        }
        (void)ParseLeadingQuotedString(cursor, prefab, sizeof(prefab));
        SpawnPointComponent* sp = owner.GetComponent<SpawnPointComponent>();
        if (sp == nullptr) {
            sp = owner.AddComponent<SpawnPointComponent>();
        }
        sp->SetSpawnName(name);
        sp->SetDefaultPrefabPath(prefab);
        return true;
    }
};

class BoxCollider2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::BoxCollider2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "box_collider_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const BoxCollider2DComponent* box = owner.GetComponent<BoxCollider2DComponent>();
        if (box == nullptr) {
            return false;
        }
        char buf[128]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %u %u %u",
                box->GetHalfExtents().x,
                box->GetHalfExtents().y,
                box->GetOffset().x,
                box->GetOffset().y,
                static_cast<unsigned>(box->GetCategoryBits()),
                static_cast<unsigned>(box->GetMaskBits()),
                box->GetIsTrigger() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float hx = 0.5F;
        float hy = 0.5F;
        float ox = 0.0F;
        float oy = 0.0F;
        unsigned cat = 1;
        unsigned mask = 0xFFFF;
        unsigned trigger = 0;
        if (std::sscanf(record.payload.CStr(), "%f %f %f %f %u %u %u", &hx, &hy, &ox, &oy, &cat, &mask, &trigger) < 7) {
            return false;
        }
        BoxCollider2DComponent* box = owner.GetComponent<BoxCollider2DComponent>();
        if (box == nullptr) {
            box = owner.AddComponent<BoxCollider2DComponent>();
        }
        box->SetHalfExtents({hx, hy});
        box->SetOffset({ox, oy});
        box->SetCategoryBits(static_cast<std::uint16_t>(cat));
        box->SetMaskBits(static_cast<std::uint16_t>(mask));
        box->SetIsTrigger(trigger != 0u);
        return true;
    }
};

class CircleCollider2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::CircleCollider2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "circle_collider_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const CircleCollider2DComponent* circle = owner.GetComponent<CircleCollider2DComponent>();
        if (circle == nullptr) {
            return false;
        }
        char buf[128]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %u %u %u",
                circle->GetRadius(),
                circle->GetOffset().x,
                circle->GetOffset().y,
                static_cast<unsigned>(circle->GetCategoryBits()),
                static_cast<unsigned>(circle->GetMaskBits()),
                circle->GetIsTrigger() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float radius = 0.5F;
        float ox = 0.0F;
        float oy = 0.0F;
        unsigned cat = 1;
        unsigned mask = 0xFFFF;
        unsigned trigger = 0;
        if (std::sscanf(record.payload.CStr(), "%f %f %f %u %u %u", &radius, &ox, &oy, &cat, &mask, &trigger) < 6) {
            return false;
        }
        CircleCollider2DComponent* circle = owner.GetComponent<CircleCollider2DComponent>();
        if (circle == nullptr) {
            circle = owner.AddComponent<CircleCollider2DComponent>();
        }
        circle->SetRadius(radius);
        circle->SetOffset({ox, oy});
        circle->SetCategoryBits(static_cast<std::uint16_t>(cat));
        circle->SetMaskBits(static_cast<std::uint16_t>(mask));
        circle->SetIsTrigger(trigger != 0u);
        return true;
    }
};

class Rigidbody2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Rigidbody2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "rigidbody_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const Rigidbody2DComponent* rb = owner.GetComponent<Rigidbody2DComponent>();
        if (rb == nullptr) {
            return false;
        }
        char buf[96]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%u %.6f %.6f %.6f",
                static_cast<unsigned>(rb->GetBodyType()),
                rb->GetGravityScale(),
                rb->GetVelocity().x,
                rb->GetVelocity().y);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        unsigned bodyType = 2;
        float gravity = 1.0F;
        float vx = 0.0F;
        float vy = 0.0F;
        if (std::sscanf(record.payload.CStr(), "%u %f %f %f", &bodyType, &gravity, &vx, &vy) < 4) {
            return false;
        }
        Rigidbody2DComponent* rb = owner.GetComponent<Rigidbody2DComponent>();
        if (rb == nullptr) {
            rb = owner.AddComponent<Rigidbody2DComponent>();
        }
        rb->SetBodyType(static_cast<RigidbodyBodyType2D>(bodyType));
        rb->SetGravityScale(gravity);
        rb->SetVelocity({vx, vy});
        return true;
    }
};

class TilemapMapSourceSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::TilemapMapSource; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "tilemap_map_source"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const TilemapMapSourceComponent* src = owner.GetComponent<TilemapMapSourceComponent>();
        if (src == nullptr) {
            return false;
        }
        char buf[512]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" \"%s\" %.6f %u %u",
                src->GetTmxPath().CStr(),
                src->GetSparkMapPath().CStr(),
                src->GetPixelsPerWorldUnit(),
                src->GetImportOnAttach() ? 1u : 0u,
                src->GetHotReload() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& world,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char tmx[256]{};
        char sparkmap[256]{};
        float ppu = 32.0F;
        unsigned importOnAttach = 1;
        unsigned hotReload = 0;
        if (!ParseLeadingQuotedString(cursor, tmx, sizeof(tmx))) {
            return false;
        }
        (void)ParseLeadingQuotedString(cursor, sparkmap, sizeof(sparkmap));
        std::sscanf(cursor, "%f %u %u", &ppu, &importOnAttach, &hotReload);
        TilemapMapSourceComponent* src = owner.GetComponent<TilemapMapSourceComponent>();
        if (src == nullptr) {
            src = owner.AddComponent<TilemapMapSourceComponent>();
        }
        src->SetTmxPath(tmx);
        src->SetSparkMapPath(sparkmap);
        src->SetPixelsPerWorldUnit(ppu);
        src->SetImportOnAttach(importOnAttach != 0u);
        src->SetHotReload(hotReload != 0u);
        (void)src->ImportNow(owner, world);
        return true;
    }
};

class Character3DAnimFsmSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Character3DAnimFsm; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "character_3d_anim_fsm"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const Character3DAnimFsmComponent* fsm = owner.GetComponent<Character3DAnimFsmComponent>();
        if (fsm == nullptr) {
            return false;
        }
        char buf[512]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "v2 %u %u %u %u %u %u %u %.6f %.6f %.6f %u %u %u %u %u %zu",
                fsm->GetIdleClipIndex(),
                fsm->GetWalkClipIndex(),
                fsm->GetRunClipIndex(),
                fsm->GetAttackClipIndex(),
                fsm->GetHurtClipIndex(),
                fsm->GetStaggerClipIndex(),
                fsm->GetDeathClipIndex(),
                fsm->GetWalkSpeedThreshold(),
                fsm->GetRunSpeedThreshold(),
                fsm->GetCrossfadeDuration(),
                fsm->IsLocomotionDrivingEnabled() ? 1u : 0u,
                fsm->IsManualClipActive() ? 1u : 0u,
                fsm->GetManualClipIndex(),
                static_cast<unsigned>(fsm->GetManualClipLoopMode()),
                fsm->IsLocomotionBlendEnabled() ? 1u : 0u,
                fsm->GetCombatBlackboardIntSlot());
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

        Character3DAnimFsmComponent* fsm = owner.GetComponent<Character3DAnimFsmComponent>();
        if (fsm == nullptr) {
            fsm = owner.AddComponent<Character3DAnimFsmComponent>();
        }

        if (std::strncmp(record.payload.CStr(), "v2 ", 3) == 0) {
            unsigned idle = 0;
            unsigned walk = 1;
            unsigned run = 0xFFFFFFFFu;
            unsigned attack = 0xFFFFFFFFu;
            unsigned hurt = 0xFFFFFFFFu;
            unsigned stagger = 0xFFFFFFFFu;
            unsigned death = 0xFFFFFFFFu;
            float walkThresh = 0.35F;
            float runThresh = 2.2F;
            float crossfade = 0.18F;
            unsigned locomotionDrive = 1;
            unsigned manualActive = 0;
            unsigned manualClip = 0;
            unsigned manualLoop = 0;
            unsigned blendEnabled = 1;
            std::size_t combatBbSlot = static_cast<std::size_t>(-1);
            if (std::sscanf(
                        record.payload.CStr() + 3,
                        "%u %u %u %u %u %u %u %f %f %f %u %u %u %u %u %zu",
                        &idle,
                        &walk,
                        &run,
                        &attack,
                        &hurt,
                        &stagger,
                        &death,
                        &walkThresh,
                        &runThresh,
                        &crossfade,
                        &locomotionDrive,
                        &manualActive,
                        &manualClip,
                        &manualLoop,
                        &blendEnabled,
                        &combatBbSlot) < 16) {
                return false;
            }
            fsm->SetLocomotionClips(idle, walk, run);
            fsm->SetCombatClips(attack, hurt, stagger, death);
            fsm->SetWalkSpeedThreshold(walkThresh);
            fsm->SetRunSpeedThreshold(runThresh);
            fsm->SetCrossfadeDuration(crossfade);
            fsm->SetLocomotionDrivingEnabled(locomotionDrive != 0u);
            fsm->SetLocomotionBlendEnabled(blendEnabled != 0u);
            fsm->SetCombatBlackboardIntSlot(combatBbSlot);
            if (manualActive != 0u) {
                fsm->SetManualClip(manualClip, static_cast<AnimLoopMode>(manualLoop));
            } else {
                fsm->ClearManualClip();
            }
            return true;
        }

        if (std::strncmp(record.payload.CStr(), "v1 ", 3) != 0) {
            return false;
        }
        unsigned idle = 0;
        unsigned walk = 1;
        unsigned run = 0xFFFFFFFFu;
        unsigned attack = 0xFFFFFFFFu;
        float walkThresh = 0.35F;
        float runThresh = 2.2F;
        float crossfade = 0.18F;
        unsigned locomotionDrive = 1;
        unsigned manualActive = 0;
        unsigned manualClip = 0;
        unsigned manualLoop = 0;
        if (std::sscanf(
                    record.payload.CStr() + 3,
                    "%u %u %u %u %f %f %f %u %u %u %u",
                    &idle,
                    &walk,
                    &run,
                    &attack,
                    &walkThresh,
                    &runThresh,
                    &crossfade,
                    &locomotionDrive,
                    &manualActive,
                    &manualClip,
                    &manualLoop) < 11) {
            return false;
        }
        fsm->SetLocomotionClips(idle, walk, run);
        fsm->SetAttackClip(attack);
        fsm->SetWalkSpeedThreshold(walkThresh);
        fsm->SetRunSpeedThreshold(runThresh);
        fsm->SetCrossfadeDuration(crossfade);
        fsm->SetLocomotionDrivingEnabled(locomotionDrive != 0u);
        if (manualActive != 0u) {
            fsm->SetManualClip(manualClip, static_cast<AnimLoopMode>(manualLoop));
        } else {
            fsm->ClearManualClip();
        }
        return true;
    }
};

class AttachmentSocketSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::AttachmentSocket; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "attachment_socket"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const AttachmentSocketComponent* sock = owner.GetComponent<AttachmentSocketComponent>();
        if (sock == nullptr) {
            return false;
        }
        const Vector3& off = sock->GetLocalOffset();
        const Quaternion& rot = sock->GetLocalRotation();
        char buf[192]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%u %.6f %.6f %.6f %.6f %.6f %.6f %.6f %u",
                sock->GetJointIndex(),
                off.x,
                off.y,
                off.z,
                rot.x,
                rot.y,
                rot.z,
                rot.w,
                sock->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        unsigned joint = 0;
        float ox = 0.0F;
        float oy = 0.0F;
        float oz = 0.0F;
        float qx = 0.0F;
        float qy = 0.0F;
        float qz = 0.0F;
        float qw = 1.0F;
        unsigned enabled = 1;
        if (std::sscanf(
                    record.payload.CStr(),
                    "%u %f %f %f %f %f %f %f %u",
                    &joint,
                    &ox,
                    &oy,
                    &oz,
                    &qx,
                    &qy,
                    &qz,
                    &qw,
                    &enabled) < 9) {
            return false;
        }
        AttachmentSocketComponent* sock = owner.GetComponent<AttachmentSocketComponent>();
        if (sock == nullptr) {
            sock = owner.AddComponent<AttachmentSocketComponent>();
        }
        sock->SetJointIndex(joint);
        sock->SetLocalOffset({ox, oy, oz});
        sock->SetLocalRotation({qx, qy, qz, qw});
        sock->SetEnabled(enabled != 0u);
        return true;
    }
};

class AnimationEventReceiverSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::AnimationEventReceiver; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "animation_event_receiver"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const AnimationEventReceiverComponent* recv = owner.GetComponent<AnimationEventReceiverComponent>();
        if (recv == nullptr) {
            return false;
        }
        Utf8String payload;
        const Array<AnimationEventMarker>& markers = recv->GetMarkers();
        char countBuf[16]{};
        std::snprintf(countBuf, sizeof(countBuf), "%zu ", markers.GetSize());
        payload.AppendUtf8(countBuf);
        for (std::size_t i = 0; i < markers.GetSize(); ++i) {
            char buf[256]{};
            std::snprintf(
                    buf,
                    sizeof(buf),
                    "%u %.6f \"%s\" ",
                    markers[i].clipIndex,
                    markers[i].normalizedTime,
                    markers[i].eventName.CStr());
            payload.AppendUtf8(buf);
        }
        out.kind = Utf8String(GetKindTag());
        out.payload = MoveTemp(payload);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        AnimationEventReceiverComponent* recv = owner.GetComponent<AnimationEventReceiverComponent>();
        if (recv == nullptr) {
            recv = owner.AddComponent<AnimationEventReceiverComponent>();
        }
        recv->ClearMarkers();
        std::size_t count = 0;
        const char* cursor = record.payload.CStr();
        if (std::sscanf(cursor, "%zu", &count) != 1) {
            return true;
        }
        while (*cursor != '\0' && *cursor != ' ') {
            ++cursor;
        }
        for (std::size_t i = 0; i < count; ++i) {
            unsigned clip = 0;
            float t = 0.0F;
            char name[128]{};
            if (std::sscanf(cursor, "%u %f", &clip, &t) < 2) {
                break;
            }
            while (*cursor != '\0' && *cursor != '"') {
                ++cursor;
            }
            if (!ParseLeadingQuotedString(cursor, name, sizeof(name))) {
                break;
            }
            recv->AddMarker(clip, t, name);
        }
        return true;
    }
};

class AnimationEventVfxSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::AnimationEventVfx; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "animation_event_vfx"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const AnimationEventVfxComponent* vfx = owner.GetComponent<AnimationEventVfxComponent>();
        if (vfx == nullptr) {
            return false;
        }
        const Array<AnimationEventVfxBinding>& bindings = vfx->GetBindings();
        const Vector3& offset = vfx->GetWorldOffset();
        Utf8String payload;
        char countBuf[16]{};
        std::snprintf(countBuf, sizeof(countBuf), "%zu ", bindings.GetSize());
        payload.AppendUtf8(countBuf);
        char offsetBuf[64]{};
        std::snprintf(offsetBuf, sizeof(offsetBuf), "%.6f %.6f %.6f ", offset.x, offset.y, offset.z);
        payload.AppendUtf8(offsetBuf);
        for (std::size_t i = 0; i < bindings.GetSize(); ++i) {
            char buf[384]{};
            std::snprintf(
                    buf,
                    sizeof(buf),
                    "\"%s\" \"%s\" ",
                    bindings[i].eventName.CStr(),
                    bindings[i].vfxAssetKey.CStr());
            payload.AppendUtf8(buf);
        }
        out.kind = Utf8String(GetKindTag());
        out.payload = MoveTemp(payload);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        AnimationEventVfxComponent* vfx = owner.GetComponent<AnimationEventVfxComponent>();
        if (vfx == nullptr) {
            vfx = owner.AddComponent<AnimationEventVfxComponent>();
        }
        vfx->ClearBindings();
        std::size_t count = 0;
        Vector3 offset{};
        const char* cursor = record.payload.CStr();
        int consumed = 0;
        if (std::sscanf(cursor, "%zu %f %f %f %n", &count, &offset.x, &offset.y, &offset.z, &consumed) < 4) {
            return true;
        }
        vfx->SetWorldOffset(offset);
        cursor += consumed;
        for (std::size_t i = 0; i < count; ++i) {
            char eventName[128]{};
            char assetKey[128]{};
            if (!ParseLeadingQuotedString(cursor, eventName, sizeof(eventName))) {
                break;
            }
            if (!ParseLeadingQuotedString(cursor, assetKey, sizeof(assetKey))) {
                break;
            }
            vfx->AddBinding(eventName, assetKey);
        }
        return true;
    }
};

class DamageableSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Damageable; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "damageable"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const DamageableComponent* dmg = owner.GetComponent<DamageableComponent>();
        if (dmg == nullptr) {
            return false;
        }
        char buf[64]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %u",
                dmg->GetDamageMultiplier(),
                dmg->IsInvulnerable() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float mult = 1.0F;
        unsigned invuln = 0;
        if (std::sscanf(record.payload.CStr(), "%f %u", &mult, &invuln) < 2) {
            return false;
        }
        DamageableComponent* dmg = owner.GetComponent<DamageableComponent>();
        if (dmg == nullptr) {
            dmg = owner.AddComponent<DamageableComponent>();
        }
        dmg->SetDamageMultiplier(mult);
        dmg->SetInvulnerable(invuln != 0u);
        return true;
    }
};

class BillboardSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Billboard; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "billboard"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const BillboardComponent* bb = owner.GetComponent<BillboardComponent>();
        if (bb == nullptr) {
            return false;
        }
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%u %u", static_cast<unsigned>(bb->GetMode()), bb->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        unsigned mode = 0;
        unsigned enabled = 1;
        if (std::sscanf(record.payload.CStr(), "%u %u", &mode, &enabled) < 2) {
            return false;
        }
        BillboardComponent* bb = owner.GetComponent<BillboardComponent>();
        if (bb == nullptr) {
            bb = owner.AddComponent<BillboardComponent>();
        }
        bb->SetMode(static_cast<BillboardMode>(mode));
        bb->SetEnabled(enabled != 0u);
        return true;
    }
};

class AudioListenerSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::AudioListener; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "audio_listener"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const AudioListenerComponent* listener = owner.GetComponent<AudioListenerComponent>();
        if (listener == nullptr) {
            return false;
        }
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%d %u", listener->GetPriority(), listener->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        int priority = 0;
        unsigned enabled = 1;
        if (std::sscanf(record.payload.CStr(), "%d %u", &priority, &enabled) < 2) {
            return false;
        }
        AudioListenerComponent* listener = owner.GetComponent<AudioListenerComponent>();
        if (listener == nullptr) {
            listener = owner.AddComponent<AudioListenerComponent>();
        }
        listener->SetPriority(priority);
        listener->SetEnabled(enabled != 0u);
        return true;
    }
};

class CameraFollow3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::CameraFollow3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "camera_follow_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const CameraFollow3DComponent* follow = owner.GetComponent<CameraFollow3DComponent>();
        if (follow == nullptr) {
            return false;
        }
        const Vector3& off = follow->GetTargetOffset();
        char buf[96]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %u",
                off.x,
                off.y,
                off.z,
                follow->GetFollowSmoothRate(),
                follow->GetLookAtTarget() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float ox = 0.0F;
        float oy = 1.6F;
        float oz = 0.0F;
        float rate = 8.0F;
        unsigned look = 1;
        if (std::sscanf(record.payload.CStr(), "%f %f %f %f %u", &ox, &oy, &oz, &rate, &look) < 5) {
            return false;
        }
        CameraFollow3DComponent* follow = owner.GetComponent<CameraFollow3DComponent>();
        if (follow == nullptr) {
            follow = owner.AddComponent<CameraFollow3DComponent>();
        }
        follow->SetTargetOffset({ox, oy, oz});
        follow->SetFollowSmoothRate(rate);
        follow->SetLookAtTarget(look != 0u);
        return true;
    }
};

class SpringArm3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::SpringArm3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "spring_arm_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const SpringArm3DComponent* arm = owner.GetComponent<SpringArm3DComponent>();
        if (arm == nullptr) {
            return false;
        }
        const Vector3& off = arm->GetSocketOffset();
        char buf[160]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f",
                off.x,
                off.y,
                off.z,
                arm->GetArmLength(),
                arm->GetYawRadians(),
                arm->GetPitchRadians(),
                arm->GetProbeRadius(),
                arm->GetMinArmLength());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float ox = 0.0F;
        float oy = 1.5F;
        float oz = 0.0F;
        float len = 4.0F;
        float yaw = 0.0F;
        float pitch = -0.25F;
        float probe = 0.2F;
        float minLen = 0.75F;
        if (std::sscanf(
                    record.payload.CStr(),
                    "%f %f %f %f %f %f %f %f",
                    &ox,
                    &oy,
                    &oz,
                    &len,
                    &yaw,
                    &pitch,
                    &probe,
                    &minLen) < 8) {
            return false;
        }
        SpringArm3DComponent* arm = owner.GetComponent<SpringArm3DComponent>();
        if (arm == nullptr) {
            arm = owner.AddComponent<SpringArm3DComponent>();
        }
        arm->SetSocketOffset({ox, oy, oz});
        arm->SetArmLength(len);
        arm->SetYawRadians(yaw);
        arm->SetPitchRadians(pitch);
        arm->SetProbeRadius(probe);
        arm->SetMinArmLength(minLen);
        return true;
    }
};

class DecalProjectorSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::DecalProjector; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "decal_projector"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const DecalProjectorComponent* decal = owner.GetComponent<DecalProjectorComponent>();
        if (decal == nullptr) {
            return false;
        }
        const Vector3& size = decal->GetSize();
        char buf[96]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %u",
                size.x,
                size.y,
                size.z,
                decal->GetOpacity(),
                decal->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float sx = 1.0F;
        float sy = 1.0F;
        float sz = 0.5F;
        float opacity = 1.0F;
        unsigned enabled = 1;
        if (std::sscanf(record.payload.CStr(), "%f %f %f %f %u", &sx, &sy, &sz, &opacity, &enabled) < 5) {
            return false;
        }
        DecalProjectorComponent* decal = owner.GetComponent<DecalProjectorComponent>();
        if (decal == nullptr) {
            decal = owner.AddComponent<DecalProjectorComponent>();
        }
        decal->SetSize({sx, sy, sz});
        decal->SetOpacity(opacity);
        decal->SetEnabled(enabled != 0u);
        return true;
    }
};

class AiAgentSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::AiAgent; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "ai_agent"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const AiAgentComponent* agent = owner.GetComponent<AiAgentComponent>();
        if (agent == nullptr) {
            return false;
        }
        Utf8String payload;
        payload.AppendUtf8("v1 ");
        char header[256]{};
        std::snprintf(
                header,
                sizeof(header),
                "%u %u %.6f %u %u %llu %llu %llu %u %zu ",
                agent->IsEnabled() ? 1u : 0u,
                agent->IsFsmEnabled() ? 1u : 0u,
                agent->GetMaxSpeed(),
                static_cast<unsigned>(agent->GetSteeringPlane()),
                agent->IsGoapEnabled() ? 1u : 0u,
                static_cast<unsigned long long>(agent->GetGoapWorldBits()),
                static_cast<unsigned long long>(agent->GetGoapGoalMask()),
                static_cast<unsigned long long>(agent->GetGoapGoalValue()),
                agent->IsFuzzyEnabled() ? 1u : 0u,
                agent->GetGoapActions().GetSize());
        payload.AppendUtf8(header);
        for (std::size_t i = 0; i < agent->GetGoapActions().GetSize(); ++i) {
            const GoapActionSpec& action = agent->GetGoapActions()[i];
            char buf[192]{};
            std::snprintf(
                    buf,
                    sizeof(buf),
                    "%llu %llu %llu %llu %.6f %u ",
                    static_cast<unsigned long long>(action.preMask),
                    static_cast<unsigned long long>(action.preValue),
                    static_cast<unsigned long long>(action.effectSetMask),
                    static_cast<unsigned long long>(action.effectClearMask),
                    action.cost,
                    action.nameId);
            payload.AppendUtf8(buf);
        }
        out.kind = Utf8String(GetKindTag());
        out.payload = MoveTemp(payload);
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
        const char* cursor = record.payload.CStr();
        if (std::strncmp(cursor, "v1 ", 3) != 0) {
            return false;
        }
        cursor += 3;
        unsigned enabled = 1;
        unsigned fsmEnabled = 0;
        float maxSpeed = 4.0F;
        unsigned plane = 0;
        unsigned goapEnabled = 0;
        unsigned long long goapWorldBits = 0;
        unsigned long long goapGoalMask = 0;
        unsigned long long goapGoalValue = 0;
        unsigned fuzzyEnabled = 0;
        std::size_t actionCount = 0;
        if (std::sscanf(
                    cursor,
                    "%u %u %f %u %u %llu %llu %llu %u %zu",
                    &enabled,
                    &fsmEnabled,
                    &maxSpeed,
                    &plane,
                    &goapEnabled,
                    &goapWorldBits,
                    &goapGoalMask,
                    &goapGoalValue,
                    &fuzzyEnabled,
                    &actionCount) < 10) {
            return false;
        }
        while (*cursor != '\0' && *cursor != ' ') {
            ++cursor;
        }
        for (int skip = 0; skip < 10; ++skip) {
            while (*cursor != '\0' && *cursor != ' ') {
                ++cursor;
            }
            while (*cursor == ' ') {
                ++cursor;
            }
        }
        AiAgentComponent* agent = owner.GetComponent<AiAgentComponent>();
        if (agent == nullptr) {
            agent = owner.AddComponent<AiAgentComponent>();
        }
        agent->SetEnabled(enabled != 0u);
        agent->SetFsmEnabled(fsmEnabled != 0u);
        agent->SetMaxSpeed(maxSpeed);
        agent->SetSteeringPlane(static_cast<AiSteeringPlane>(plane));
        agent->SetGoapEnabled(goapEnabled != 0u);
        agent->SetGoapWorldBits(static_cast<std::uint64_t>(goapWorldBits));
        agent->SetGoapGoal(static_cast<std::uint64_t>(goapGoalMask), static_cast<std::uint64_t>(goapGoalValue));
        agent->SetFuzzyEnabled(fuzzyEnabled != 0u);
        agent->GetGoapActions().Clear();
        for (std::size_t i = 0; i < actionCount; ++i) {
            unsigned long long preMask = 0;
            unsigned long long preValue = 0;
            unsigned long long effectSetMask = 0;
            unsigned long long effectClearMask = 0;
            float cost = 1.0F;
            unsigned nameId = 0;
            if (std::sscanf(
                        cursor,
                        "%llu %llu %llu %llu %f %u",
                        &preMask,
                        &preValue,
                        &effectSetMask,
                        &effectClearMask,
                        &cost,
                        &nameId) < 6) {
                break;
            }
            for (int skip = 0; skip < 6; ++skip) {
                while (*cursor != '\0' && *cursor != ' ') {
                    ++cursor;
                }
                while (*cursor == ' ') {
                    ++cursor;
                }
            }
            GoapActionSpec action{};
            action.preMask = static_cast<std::uint64_t>(preMask);
            action.preValue = static_cast<std::uint64_t>(preValue);
            action.effectSetMask = static_cast<std::uint64_t>(effectSetMask);
            action.effectClearMask = static_cast<std::uint64_t>(effectClearMask);
            action.cost = cost;
            action.nameId = nameId;
            agent->GetGoapActions().PushBack(action);
        }
        return true;
    }
};

class LevelPortalSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::LevelPortal; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "level_portal"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const LevelPortalComponent* portal = owner.GetComponent<LevelPortalComponent>();
        if (portal == nullptr) {
            return false;
        }
        char buf[640]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" \"%s\" %.6f %u %u",
                portal->GetDestinationScenePath().CStr(),
                portal->GetSpawnName().CStr(),
                portal->GetProximityRadiusM(),
                portal->IsEnabled() ? 1u : 0u,
                portal->GetRequireInteract() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char path[512]{};
        char spawn[256]{};
        float radius = 2.8F;
        unsigned enabled = 1u;
        unsigned requireInteract = 0u;
        if (!ParseLeadingQuotedString(cursor, path, sizeof(path))) {
            return false;
        }
        if (!ParseLeadingQuotedString(cursor, spawn, sizeof(spawn))) {
            return false;
        }
        const int parsed = std::sscanf(cursor, "%f %u %u", &radius, &enabled, &requireInteract);
        if (parsed < 1) {
            return false;
        }
        LevelPortalComponent* portal = owner.GetComponent<LevelPortalComponent>();
        if (portal == nullptr) {
            portal = owner.AddComponent<LevelPortalComponent>();
        }
        portal->SetDestinationScenePath(path);
        portal->SetSpawnName(spawn);
        portal->SetProximityRadiusM(radius);
        portal->SetEnabled(enabled != 0u);
        if (parsed >= 3) {
            portal->SetRequireInteract(requireInteract != 0u);
        }
        return true;
    }
};

class LevelPresentationSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::LevelPresentation; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "level_presentation"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const LevelPresentationComponent* presentation = owner.GetComponent<LevelPresentationComponent>();
        if (presentation == nullptr) {
            return false;
        }
        char buf[64]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%u %u %.6f",
                static_cast<unsigned>(presentation->GetLightingProfile()),
                presentation->GetEnableIbl() ? 1u : 0u,
                presentation->GetExposureOverride());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        unsigned profile = 0u;
        unsigned ibl = 1u;
        float exposure = 0.0F;
        if (std::sscanf(record.payload.CStr(), "%u %u %f", &profile, &ibl, &exposure) < 2) {
            return false;
        }
        LevelPresentationComponent* presentation = owner.GetComponent<LevelPresentationComponent>();
        if (presentation == nullptr) {
            presentation = owner.AddComponent<LevelPresentationComponent>();
        }
        presentation->SetLightingProfile(static_cast<SceneLightingProfile>(profile));
        presentation->SetEnableIbl(ibl != 0u);
        presentation->SetExposureOverride(exposure);
        return true;
    }
};

class EncounterMarkerSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::EncounterMarker; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "encounter_marker"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const EncounterMarkerComponent* marker = owner.GetComponent<EncounterMarkerComponent>();
        if (marker == nullptr) {
            return false;
        }
        char buf[320]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" %u",
                marker->GetEncounterId().CStr(),
                marker->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char id[256]{};
        unsigned enabled = 1u;
        if (!ParseLeadingQuotedString(cursor, id, sizeof(id))) {
            return false;
        }
        (void)std::sscanf(cursor, "%u", &enabled);
        EncounterMarkerComponent* marker = owner.GetComponent<EncounterMarkerComponent>();
        if (marker == nullptr) {
            marker = owner.AddComponent<EncounterMarkerComponent>();
        }
        marker->SetEncounterId(id);
        marker->SetEnabled(enabled != 0u);
        return true;
    }
};

class InteractableSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Interactable; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "interactable"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const InteractableComponent* interact = owner.GetComponent<InteractableComponent>();
        if (interact == nullptr) {
            return false;
        }
        char buf[512]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" %.6f \"%s\" %u",
                interact->GetPromptText(),
                interact->GetInteractionRadius(),
                interact->GetRequiredInstigatorTag(),
                interact->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char prompt[256]{};
        char tag[256]{};
        float radius = 1.25F;
        unsigned enabled = 1u;
        if (!ParseLeadingQuotedString(cursor, prompt, sizeof(prompt))) {
            return false;
        }
        while (*cursor == ' ' || *cursor == '\t') {
            ++cursor;
        }
        if (std::sscanf(cursor, "%f", &radius) < 1) {
            return false;
        }
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '"') {
            ++cursor;
        }
        while (*cursor == ' ' || *cursor == '\t') {
            ++cursor;
        }
        if (*cursor == '"') {
            if (!ParseLeadingQuotedString(cursor, tag, sizeof(tag))) {
                tag[0] = '\0';
            }
        } else {
            tag[0] = '\0';
        }
        while (*cursor == ' ' || *cursor == '\t') {
            ++cursor;
        }
        (void)std::sscanf(cursor, "%u", &enabled);
        InteractableComponent* interact = owner.GetComponent<InteractableComponent>();
        if (interact == nullptr) {
            interact = owner.AddComponent<InteractableComponent>();
        }
        interact->SetPromptText(prompt);
        interact->SetInteractionRadius(radius);
        interact->SetRequiredInstigatorTag(tag);
        interact->SetEnabled(enabled != 0u);
        return true;
    }
};

class PickupSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Pickup; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "pickup"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const PickupComponent* pickup = owner.GetComponent<PickupComponent>();
        if (pickup == nullptr) {
            return false;
        }
        char buf[320]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" %d %u %u",
                pickup->GetItemId(),
                pickup->GetQuantity(),
                pickup->GetAutoCollectOnTriggerEnter() ? 1u : 0u,
                pickup->GetDestroyOwnerOnCollect() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char itemId[256]{};
        int quantity = 1;
        unsigned autoCollect = 1u;
        unsigned destroyOwner = 1u;
        if (!ParseLeadingQuotedString(cursor, itemId, sizeof(itemId))) {
            return false;
        }
        if (std::sscanf(cursor, "%d %u %u", &quantity, &autoCollect, &destroyOwner) < 1) {
            return false;
        }
        PickupComponent* pickup = owner.GetComponent<PickupComponent>();
        if (pickup == nullptr) {
            pickup = owner.AddComponent<PickupComponent>();
        }
        pickup->SetItemId(itemId);
        pickup->SetQuantity(quantity);
        pickup->SetAutoCollectOnTriggerEnter(autoCollect != 0u);
        pickup->SetDestroyOwnerOnCollect(destroyOwner != 0u);
        return true;
    }
};

class GameplayTeamSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::GameplayTeam; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "gameplay_team"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const GameplayTeamComponent* team = owner.GetComponent<GameplayTeamComponent>();
        if (team == nullptr) {
            return false;
        }
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%d", team->GetTeamId());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        int teamId = 0;
        if (std::sscanf(record.payload.CStr(), "%d", &teamId) != 1) {
            return false;
        }
        GameplayTeamComponent* team = owner.GetComponent<GameplayTeamComponent>();
        if (team == nullptr) {
            team = owner.AddComponent<GameplayTeamComponent>();
        }
        team->SetTeamId(teamId);
        return true;
    }
};

class CombatHurtFlash3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::CombatHurtFlash3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "combat_hurt_flash_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const CombatHurtFlash3DComponent* flash = owner.GetComponent<CombatHurtFlash3DComponent>();
        if (flash == nullptr) {
            return false;
        }
        const Vector3& tint = flash->GetHurtTint();
        char buf[64]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f",
                flash->GetFlashDuration(),
                tint.x,
                tint.y,
                tint.z);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float duration = 0.14F;
        float r = 1.0F;
        float g = 0.35F;
        float b = 0.35F;
        if (std::sscanf(record.payload.CStr(), "%f %f %f %f", &duration, &r, &g, &b) < 4) {
            return false;
        }
        CombatHurtFlash3DComponent* flash = owner.GetComponent<CombatHurtFlash3DComponent>();
        if (flash == nullptr) {
            flash = owner.AddComponent<CombatHurtFlash3DComponent>();
        }
        flash->SetFlashDuration(duration);
        flash->SetHurtTint({r, g, b});
        return true;
    }
};

class SpawnPoint2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::SpawnPoint2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "spawn_point_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const SpawnPoint2DComponent* sp = owner.GetComponent<SpawnPoint2DComponent>();
        if (sp == nullptr) {
            return false;
        }
        char buf[320]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" %.6f %u %d",
                sp->GetSpawnName().CStr(),
                sp->GetFacingRadians(),
                sp->GetUseTransformFacing() ? 1u : 0u,
                sp->GetTeamId());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char name[256]{};
        float facing = 0.0F;
        unsigned useTransform = 1u;
        int teamId = 0;
        if (!ParseLeadingQuotedString(cursor, name, sizeof(name))) {
            return false;
        }
        if (std::sscanf(cursor, "%f %u %d", &facing, &useTransform, &teamId) < 1) {
            return false;
        }
        SpawnPoint2DComponent* sp = owner.GetComponent<SpawnPoint2DComponent>();
        if (sp == nullptr) {
            sp = owner.AddComponent<SpawnPoint2DComponent>();
        }
        sp->SetSpawnName(name);
        sp->SetFacingRadians(facing);
        sp->SetUseTransformFacing(useTransform != 0u);
        sp->SetTeamId(teamId);
        return true;
    }
};

class Hurtbox3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Hurtbox3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "hurtbox_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const Hurtbox3DComponent* hurt = owner.GetComponent<Hurtbox3DComponent>();
        if (hurt == nullptr) {
            return false;
        }
        const Vector3 offset = hurt->GetLocalOffset();
        char buf[128]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %.6f %u %u %u",
                offset.x,
                offset.y,
                offset.z,
                hurt->GetRadius(),
                hurt->GetInvulnerabilitySeconds(),
                static_cast<unsigned>(hurt->GetCategoryBits()),
                static_cast<unsigned>(hurt->GetMaskBits()),
                hurt->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float ox = 0.0F;
        float oy = 0.9F;
        float oz = 0.0F;
        float radius = 0.55F;
        float invuln = 0.35F;
        unsigned category = 1u << 2;
        unsigned mask = 0xFFFFu;
        unsigned enabled = 1u;
        if (std::sscanf(
                    record.payload.CStr(),
                    "%f %f %f %f %f %u %u %u",
                    &ox,
                    &oy,
                    &oz,
                    &radius,
                    &invuln,
                    &category,
                    &mask,
                    &enabled)
            < 5) {
            return false;
        }
        Hurtbox3DComponent* hurt = owner.GetComponent<Hurtbox3DComponent>();
        if (hurt == nullptr) {
            hurt = owner.AddComponent<Hurtbox3DComponent>();
        }
        hurt->SetLocalOffset({ox, oy, oz});
        hurt->SetRadius(radius);
        hurt->SetInvulnerabilitySeconds(invuln);
        hurt->SetCategoryBits(static_cast<std::uint16_t>(category));
        hurt->SetMaskBits(static_cast<std::uint16_t>(mask));
        hurt->SetEnabled(enabled != 0u);
        return true;
    }
};

class PhysicsLayer3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::PhysicsLayer3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "physics_layer_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const PhysicsLayer3DComponent* layer = owner.GetComponent<PhysicsLayer3DComponent>();
        if (layer == nullptr) {
            return false;
        }
        char buf[48]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%u %u %u",
                static_cast<unsigned>(layer->GetCategoryBits()),
                static_cast<unsigned>(layer->GetMaskBits()),
                layer->GetIsTrigger() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        unsigned category = 0u;
        unsigned mask = 0xFFFFu;
        unsigned trigger = 0u;
        if (std::sscanf(record.payload.CStr(), "%u %u %u", &category, &mask, &trigger) < 2) {
            return false;
        }
        PhysicsLayer3DComponent* layer = owner.GetComponent<PhysicsLayer3DComponent>();
        if (layer == nullptr) {
            layer = owner.AddComponent<PhysicsLayer3DComponent>();
        }
        layer->SetCategoryBits(static_cast<std::uint16_t>(category));
        layer->SetMaskBits(static_cast<std::uint16_t>(mask));
        layer->SetIsTrigger(trigger != 0u);
        return true;
    }
};

class HitscanWeapon3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::HitscanWeapon3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "hitscan_weapon_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const HitscanWeapon3DComponent* weapon = owner.GetComponent<HitscanWeapon3DComponent>();
        if (weapon == nullptr) {
            return false;
        }
        char buf[160]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %d %d %d %d",
                weapon->damage,
                weapon->maxRangeM,
                weapon->fireCooldownSeconds,
                weapon->reloadSeconds,
                weapon->magCapacity,
                weapon->reserveCapacity,
                weapon->GetAmmoInMag(),
                weapon->GetAmmoReserve());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float damage = 34.0F;
        float range = 120.0F;
        float fireCd = 0.12F;
        float reload = 1.35F;
        int magCap = 24;
        int resCap = 96;
        int ammoMag = -1;
        int ammoRes = -1;
        if (std::sscanf(
                    record.payload.CStr(),
                    "%f %f %f %f %d %d %d %d",
                    &damage,
                    &range,
                    &fireCd,
                    &reload,
                    &magCap,
                    &resCap,
                    &ammoMag,
                    &ammoRes)
            < 6) {
            return false;
        }
        HitscanWeapon3DComponent* weapon = owner.GetComponent<HitscanWeapon3DComponent>();
        if (weapon == nullptr) {
            weapon = owner.AddComponent<HitscanWeapon3DComponent>();
        }
        weapon->damage = damage;
        weapon->maxRangeM = range;
        weapon->fireCooldownSeconds = fireCd;
        weapon->reloadSeconds = reload;
        weapon->magCapacity = magCap;
        weapon->reserveCapacity = resCap;
        if (ammoMag >= 0 && ammoRes >= 0) {
            weapon->RestoreAmmoState(ammoMag, ammoRes);
        } else {
            weapon->ResetAmmoFromCapacity();
        }
        return true;
    }
};

class AmmoGrant3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::AmmoGrant3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "ammo_grant_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const AmmoGrant3DComponent* grant = owner.GetComponent<AmmoGrant3DComponent>();
        if (grant == nullptr) {
            return false;
        }
        char buf[48]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%d %d %u %u %u",
                grant->GetMagazineAmmo(),
                grant->GetReserveAmmo(),
                grant->GetDestroyOwnerOnGrant() ? 1u : 0u,
                grant->IsEnabled() ? 1u : 0u,
                grant->GetGrantOnce() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        int mag = 12;
        int reserve = 24;
        unsigned destroyOwner = 0u;
        unsigned enabled = 1u;
        unsigned grantOnce = 1u;
        const int parsed = std::sscanf(
                record.payload.CStr(), "%d %d %u %u %u", &mag, &reserve, &destroyOwner, &enabled, &grantOnce);
        if (parsed < 2) {
            return false;
        }
        AmmoGrant3DComponent* grant = owner.GetComponent<AmmoGrant3DComponent>();
        if (grant == nullptr) {
            grant = owner.AddComponent<AmmoGrant3DComponent>();
        }
        grant->SetMagazineAmmo(mag);
        grant->SetReserveAmmo(reserve);
        grant->SetDestroyOwnerOnGrant(destroyOwner != 0u);
        grant->SetEnabled(enabled != 0u);
        if (parsed >= 5) {
            grant->SetGrantOnce(grantOnce != 0u);
        }
        return true;
    }
};

class LastCheckpoint3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::LastCheckpoint3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "last_checkpoint_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const LastCheckpoint3DComponent* state = owner.GetComponent<LastCheckpoint3DComponent>();
        if (state == nullptr) {
            return false;
        }
        char buf[512]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" \"%s\"",
                state->GetCheckpointName().CStr(),
                state->GetMapPath().CStr());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char name[256]{};
        char map[256]{};
        if (!ParseLeadingQuotedString(cursor, name, sizeof(name))) {
            return false;
        }
        (void)ParseLeadingQuotedString(cursor, map, sizeof(map));
        LastCheckpoint3DComponent* state = owner.GetComponent<LastCheckpoint3DComponent>();
        if (state == nullptr) {
            state = owner.AddComponent<LastCheckpoint3DComponent>();
        }
        state->SetCheckpointName(name);
        state->SetMapPath(map);
        return true;
    }
};

class CheckpointVolume3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::CheckpointVolume3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "checkpoint_volume_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const CheckpointVolume3DComponent* volume = owner.GetComponent<CheckpointVolume3DComponent>();
        if (volume == nullptr) {
            return false;
        }
        char buf[512]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" \"%s\" %u",
                volume->GetCheckpointName().CStr(),
                volume->GetMapPath().CStr(),
                volume->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char name[256]{};
        char map[256]{};
        unsigned enabled = 1u;
        if (!ParseLeadingQuotedString(cursor, name, sizeof(name))) {
            return false;
        }
        (void)ParseLeadingQuotedString(cursor, map, sizeof(map));
        (void)std::sscanf(cursor, "%u", &enabled);
        CheckpointVolume3DComponent* volume = owner.GetComponent<CheckpointVolume3DComponent>();
        if (volume == nullptr) {
            volume = owner.AddComponent<CheckpointVolume3DComponent>();
        }
        volume->SetCheckpointName(name);
        volume->SetMapPath(map);
        volume->SetEnabled(enabled != 0u);
        return true;
    }
};

class DamageZone3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::DamageZone3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "damage_zone_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const DamageZone3DComponent* zone = owner.GetComponent<DamageZone3DComponent>();
        if (zone == nullptr) {
            return false;
        }
        const Vector3 offset = zone->GetLocalOffset();
        char buf[96]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %.6f %u",
                offset.x,
                offset.y,
                offset.z,
                zone->GetRadius(),
                zone->GetDamagePerSecond(),
                zone->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float ox = 0.0F;
        float oy = 0.0F;
        float oz = 0.0F;
        float radius = 2.0F;
        float dps = 18.0F;
        unsigned enabled = 1u;
        if (std::sscanf(record.payload.CStr(), "%f %f %f %f %f %u", &ox, &oy, &oz, &radius, &dps, &enabled) < 5) {
            return false;
        }
        DamageZone3DComponent* zone = owner.GetComponent<DamageZone3DComponent>();
        if (zone == nullptr) {
            zone = owner.AddComponent<DamageZone3DComponent>();
        }
        zone->SetLocalOffset({ox, oy, oz});
        zone->SetRadius(radius);
        zone->SetDamagePerSecond(dps);
        zone->SetEnabled(enabled != 0u);
        return true;
    }
};

class ShootingTarget3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::ShootingTarget3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "shooting_target_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const ShootingTarget3DComponent* target = owner.GetComponent<ShootingTarget3DComponent>();
        if (target == nullptr) {
            return false;
        }
        char buf[32]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %u",
                target->GetRegenDelaySeconds(),
                target->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float delay = 2.5F;
        unsigned enabled = 1u;
        if (std::sscanf(record.payload.CStr(), "%f %u", &delay, &enabled) < 1) {
            return false;
        }
        ShootingTarget3DComponent* target = owner.GetComponent<ShootingTarget3DComponent>();
        if (target == nullptr) {
            target = owner.AddComponent<ShootingTarget3DComponent>();
        }
        target->SetRegenDelaySeconds(delay);
        target->SetEnabled(enabled != 0u);
        return true;
    }
};

class DamageZone2DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::DamageZone2D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "damage_zone_2d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const DamageZone2DComponent* zone = owner.GetComponent<DamageZone2DComponent>();
        if (zone == nullptr) {
            return false;
        }
        const Vector2 offset = zone->GetLocalOffset();
        const Vector2 half = zone->GetHalfExtents();
        char buf[160]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%u %.6f %.6f %.6f %.6f %.6f %.6f %u %u %u",
                static_cast<unsigned>(zone->GetShape()),
                offset.x,
                offset.y,
                half.x,
                half.y,
                zone->GetRadius(),
                zone->GetDamagePerSecond(),
                static_cast<unsigned>(zone->GetCategoryBits()),
                static_cast<unsigned>(zone->GetMaskBits()),
                zone->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        unsigned shape = 0u;
        float ox = 0.0F;
        float oy = 0.0F;
        float hx = 1.0F;
        float hy = 1.0F;
        float radius = 1.0F;
        float dps = 10.0F;
        unsigned category = 1u;
        unsigned mask = 0xFFFFu;
        unsigned enabled = 1u;
        if (std::sscanf(
                    record.payload.CStr(),
                    "%u %f %f %f %f %f %f %u %u %u",
                    &shape,
                    &ox,
                    &oy,
                    &hx,
                    &hy,
                    &radius,
                    &dps,
                    &category,
                    &mask,
                    &enabled)
            < 7) {
            return false;
        }
        DamageZone2DComponent* zone = owner.GetComponent<DamageZone2DComponent>();
        if (zone == nullptr) {
            zone = owner.AddComponent<DamageZone2DComponent>();
        }
        zone->SetShape(static_cast<DamageZone2DShape>(shape));
        zone->SetLocalOffset({ox, oy});
        zone->SetHalfExtents({hx, hy});
        zone->SetRadius(radius);
        zone->SetDamagePerSecond(dps);
        zone->SetCategoryBits(static_cast<std::uint16_t>(category));
        zone->SetMaskBits(static_cast<std::uint16_t>(mask));
        zone->SetEnabled(enabled != 0u);
        zone->SyncCollider(owner);
        return true;
    }
};

class Projectile3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Projectile3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "projectile_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const Projectile3DComponent* projectile = owner.GetComponent<Projectile3DComponent>();
        if (projectile == nullptr) {
            return false;
        }
        const Vector3 vel = projectile->GetVelocity();
        char buf[128]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%.6f %.6f %.6f %.6f %.6f %.6f %u",
                projectile->GetRadius(),
                projectile->GetDamage(),
                projectile->GetLifetimeSeconds(),
                vel.x,
                vel.y,
                vel.z,
                projectile->IsActive() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        float radius = 0.12F;
        float damage = 25.0F;
        float life = 4.0F;
        float vx = 0.0F;
        float vy = 0.0F;
        float vz = 0.0F;
        unsigned active = 0u;
        if (std::sscanf(record.payload.CStr(), "%f %f %f %f %f %f %u", &radius, &damage, &life, &vx, &vy, &vz, &active)
            < 6) {
            return false;
        }
        Projectile3DComponent* projectile = owner.GetComponent<Projectile3DComponent>();
        if (projectile == nullptr) {
            projectile = owner.AddComponent<Projectile3DComponent>();
        }
        projectile->SetRadius(radius);
        projectile->SetDamage(damage);
        projectile->SetLifetimeSeconds(life);
        if (active != 0u) {
            projectile->Activate(owner.GetWorldMatrix().TranslationVector(), {vx, vy, vz}, nullptr);
        } else {
            projectile->SetVelocity({vx, vy, vz});
            projectile->Deactivate();
        }
        return true;
    }
};

class Usable3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::Usable3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "usable_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const Usable3DComponent* usable = owner.GetComponent<Usable3DComponent>();
        if (usable == nullptr) {
            return false;
        }
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%d %u", usable->GetUseKeyCode(), usable->IsEnabled() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        int key = 69;
        unsigned enabled = 1u;
        if (std::sscanf(record.payload.CStr(), "%d %u", &key, &enabled) < 1) {
            return false;
        }
        Usable3DComponent* usable = owner.GetComponent<Usable3DComponent>();
        if (usable == nullptr) {
            usable = owner.AddComponent<Usable3DComponent>();
        }
        usable->SetUseKeyCode(key);
        usable->SetEnabled(enabled != 0u);
        return true;
    }
};

class WeaponPickup3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::WeaponPickup3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "weapon_pickup_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const WeaponPickup3DComponent* pickup = owner.GetComponent<WeaponPickup3DComponent>();
        if (pickup == nullptr) {
            return false;
        }
        char buf[320]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" %u %u %u",
                pickup->GetWeaponId().CStr(),
                pickup->GetUseTemplateFromOwner() ? 1u : 0u,
                pickup->GetDestroyOwnerOnPickup() ? 1u : 0u,
                pickup->GetPickupOnce() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char id[256]{};
        unsigned useTemplate = 1u;
        unsigned destroyOwner = 0u;
        unsigned pickupOnce = 1u;
        if (!ParseLeadingQuotedString(cursor, id, sizeof(id))) {
            return false;
        }
        const int tailFields = std::sscanf(cursor, "%u %u %u", &useTemplate, &destroyOwner, &pickupOnce);
        WeaponPickup3DComponent* pickup = owner.GetComponent<WeaponPickup3DComponent>();
        if (pickup == nullptr) {
            pickup = owner.AddComponent<WeaponPickup3DComponent>();
        }
        pickup->SetWeaponId(id);
        pickup->SetUseTemplateFromOwner(useTemplate != 0u);
        pickup->SetDestroyOwnerOnPickup(destroyOwner != 0u);
        if (tailFields >= 3) {
            pickup->SetPickupOnce(pickupOnce != 0u);
        }
        return true;
    }
};

class WeaponLoadout3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::WeaponLoadout3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "weapon_loadout_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const WeaponLoadout3DComponent* loadout = owner.GetComponent<WeaponLoadout3DComponent>();
        if (loadout == nullptr) {
            return false;
        }
        const WeaponLoadout3DComponent::Slot& slot = loadout->GetSlot(0);
        char buf[256]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%d \"%.64s\" %.6f %.6f %.6f %.6f %d %d",
                loadout->GetActiveSlot(),
                slot.weaponId.CStr(),
                slot.damage,
                slot.maxRangeM,
                slot.fireCooldownSeconds,
                slot.reloadSeconds,
                slot.magCapacity,
                slot.reserveCapacity);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        int active = 0;
        char id[256]{};
        WeaponLoadout3DComponent::Slot slot{};
        if (std::sscanf(
                    record.payload.CStr(),
                    "%d \"%255[^\"]\" %f %f %f %f %d %d",
                    &active,
                    id,
                    &slot.damage,
                    &slot.maxRangeM,
                    &slot.fireCooldownSeconds,
                    &slot.reloadSeconds,
                    &slot.magCapacity,
                    &slot.reserveCapacity)
            < 7) {
            return false;
        }
        WeaponLoadout3DComponent* loadout = owner.GetComponent<WeaponLoadout3DComponent>();
        if (loadout == nullptr) {
            loadout = owner.AddComponent<WeaponLoadout3DComponent>();
        }
        slot.occupied = true;
        slot.weaponId = Utf8String(id);
        loadout->InitializeDefaultSlot(id);
        loadout->AddOrReplaceSlot(slot);
        if (HitscanWeapon3DComponent* weapon = owner.GetComponent<HitscanWeapon3DComponent>()) {
            loadout->TryEquipSlot(active, *weapon);
        }
        return true;
    }
};

class EnemySpawnPoint3DSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::EnemySpawnPoint3D; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "enemy_spawn_point_3d"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const EnemySpawnPoint3DComponent* spawn = owner.GetComponent<EnemySpawnPoint3DComponent>();
        if (spawn == nullptr) {
            return false;
        }
        char buf[512]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" %u %d %.6f",
                spawn->GetPrefabPath().CStr(),
                spawn->GetSpawnOnMapStart() ? 1u : 0u,
                spawn->GetWaveCount(),
                spawn->GetSpawnIntervalSeconds());
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char path[512]{};
        unsigned onStart = 1u;
        int waves = 1;
        float interval = 0.0F;
        if (!ParseLeadingQuotedString(cursor, path, sizeof(path))) {
            return false;
        }
        (void)std::sscanf(cursor, "%u %d %f", &onStart, &waves, &interval);
        EnemySpawnPoint3DComponent* spawn = owner.GetComponent<EnemySpawnPoint3DComponent>();
        if (spawn == nullptr) {
            spawn = owner.AddComponent<EnemySpawnPoint3DComponent>();
        }
        spawn->SetPrefabPath(path);
        spawn->SetSpawnOnMapStart(onStart != 0u);
        spawn->SetWaveCount(waves);
        spawn->SetSpawnIntervalSeconds(interval);
        return true;
    }
};

class ObjectiveMarkerSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::ObjectiveMarker; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "objective_marker"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const ObjectiveMarkerComponent* objective = owner.GetComponent<ObjectiveMarkerComponent>();
        if (objective == nullptr) {
            return false;
        }
        char buf[512]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "\"%s\" \"%s\" %d %d %u",
                objective->GetObjectiveId().CStr(),
                objective->GetDisplayName().CStr(),
                objective->GetRequiredCount(),
                objective->GetCompletedCount(),
                objective->IsCompleted() ? 1u : 0u);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
        return true;
    }

    [[nodiscard]] bool TryRestore(
            GameObject& owner,
            const ComponentRecord& record,
            GameWorld& /*world*/,
            const SceneApplyContext& /*ctx*/) const override {
        if (!KindTagEquals(record.kind, GetKindTag())) {
            return false;
        }
        const char* cursor = record.payload.CStr();
        char id[256]{};
        char display[256]{};
        int required = 1;
        int completed = 0;
        unsigned done = 0u;
        if (!ParseLeadingQuotedString(cursor, id, sizeof(id))) {
            return false;
        }
        (void)ParseLeadingQuotedString(cursor, display, sizeof(display));
        (void)std::sscanf(cursor, "%d %d %u", &required, &completed, &done);
        ObjectiveMarkerComponent* objective = owner.GetComponent<ObjectiveMarkerComponent>();
        if (objective == nullptr) {
            objective = owner.AddComponent<ObjectiveMarkerComponent>();
        }
        objective->SetObjectiveId(id);
        objective->SetDisplayName(display);
        objective->SetRequiredCount(required);
        objective->SetCompletedCount(completed);
        objective->SetCompleted(done != 0u);
        return true;
    }
};

class NavMeshAgentSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::NavMeshAgent; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "nav_mesh_agent"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const NavMeshAgentComponent* agent = owner.GetComponent<NavMeshAgentComponent>();
        if (agent == nullptr) {
            return false;
        }
        const GameObject* patrol = agent->GetPatrolPathObject();
        const Vector2 origin = agent->GetGridOriginXZ();
        char buf[192]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "%u %u %.6f %.6f %.6f %d %d %llu",
                agent->IsEnabled() ? 1u : 0u,
                agent->UseGridPathfinding() ? 1u : 0u,
                origin.x,
                origin.y,
                agent->GetGridCellSize(),
                static_cast<int>(agent->GetGridWidth()),
                static_cast<int>(agent->GetGridHeight()),
                patrol != nullptr ? static_cast<unsigned long long>(patrol->GetId()) : 0ull);
        out.kind = Utf8String(GetKindTag());
        out.payload = Utf8String(buf);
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
        unsigned enabled = 1u;
        unsigned useGrid = 0u;
        float ox = 0.0F;
        float oy = 0.0F;
        float cell = 1.0F;
        int width = 64;
        int height = 64;
        unsigned long long patrolId = 0ull;
        if (std::sscanf(
                    record.payload.CStr(),
                    "%u %u %f %f %f %d %d %llu",
                    &enabled,
                    &useGrid,
                    &ox,
                    &oy,
                    &cell,
                    &width,
                    &height,
                    &patrolId)
            < 7) {
            return false;
        }
        NavMeshAgentComponent* agent = owner.GetComponent<NavMeshAgentComponent>();
        if (agent == nullptr) {
            agent = owner.AddComponent<NavMeshAgentComponent>();
        }
        agent->SetEnabled(enabled != 0u);
        agent->SetUseGridPathfinding(useGrid != 0u);
        agent->SetGridOriginXZ({ox, oy});
        agent->SetGridCellSize(cell);
        agent->SetGridWidth(width);
        agent->SetGridHeight(height);
        agent->SetPatrolPathObject(ComponentSnapshotPayload::ResolveEntityRef(ctx, patrolId));
        return true;
    }
};

class PerceptionSensorSnapshotHandler final : public IComponentSnapshotHandler {
public:
    [[nodiscard]] ComponentKind GetKind() const noexcept override { return ComponentKind::PerceptionSensor; }
    [[nodiscard]] const char* GetKindTag() const noexcept override { return "perception_sensor"; }

    [[nodiscard]] bool TryCapture(
            const GameObject& owner,
            const SceneCaptureContext& /*ctx*/,
            ComponentRecord& out) const override {
        const PerceptionSensorComponent* sensor = owner.GetComponent<PerceptionSensorComponent>();
        if (sensor == nullptr) {
            return false;
        }
        char buf[128]{};
        std::snprintf(
                buf,
                sizeof(buf),
                "v1 %u %.6f %.6f %.6f %u",
                sensor->IsEnabled() ? 1u : 0u,
                sensor->GetSightRadius(),
                sensor->GetHearingRadius(),
                sensor->GetSightFovDegrees(),
                static_cast<unsigned>(sensor->GetTargetCategoryMask()));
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
        if (std::strncmp(record.payload.CStr(), "v1 ", 3) != 0) {
            return false;
        }
        unsigned enabled = 1;
        float sightRadius = 12.0F;
        float hearingRadius = 8.0F;
        float sightFov = 120.0F;
        unsigned targetMask = 0xFFFF;
        if (std::sscanf(
                    record.payload.CStr() + 3,
                    "%u %f %f %f %u",
                    &enabled,
                    &sightRadius,
                    &hearingRadius,
                    &sightFov,
                    &targetMask) < 5) {
            return false;
        }
        PerceptionSensorComponent* sensor = owner.GetComponent<PerceptionSensorComponent>();
        if (sensor == nullptr) {
            sensor = owner.AddComponent<PerceptionSensorComponent>();
        }
        sensor->SetEnabled(enabled != 0u);
        sensor->SetSightRadius(sightRadius);
        sensor->SetHearingRadius(hearingRadius);
        sensor->SetSightFovDegrees(sightFov);
        sensor->SetTargetCategoryMask(static_cast<std::uint16_t>(targetMask));
        sensor->ClearDetected();
        return true;
    }
};

}  // namespace

void RegisterGameplaySnapshotHandlers(ComponentSnapshotRegistry& registry) {
    RegisterHandler<LevelPortalSnapshotHandler>(registry);
    RegisterHandler<LevelPresentationSnapshotHandler>(registry);
    RegisterHandler<EncounterMarkerSnapshotHandler>(registry);
    RegisterHandler<HitscanWeapon3DSnapshotHandler>(registry);
    RegisterHandler<AmmoGrant3DSnapshotHandler>(registry);
    RegisterHandler<LastCheckpoint3DSnapshotHandler>(registry);
    RegisterHandler<CheckpointVolume3DSnapshotHandler>(registry);
    RegisterHandler<DamageZone3DSnapshotHandler>(registry);
    RegisterHandler<ShootingTarget3DSnapshotHandler>(registry);
    RegisterHandler<DamageZone2DSnapshotHandler>(registry);
    RegisterHandler<Projectile3DSnapshotHandler>(registry);
    RegisterHandler<Usable3DSnapshotHandler>(registry);
    RegisterHandler<WeaponPickup3DSnapshotHandler>(registry);
    RegisterHandler<WeaponLoadout3DSnapshotHandler>(registry);
    RegisterHandler<EnemySpawnPoint3DSnapshotHandler>(registry);
    RegisterHandler<ObjectiveMarkerSnapshotHandler>(registry);
    RegisterHandler<SpawnPointSnapshotHandler>(registry);
    RegisterHandler<SpawnPoint2DSnapshotHandler>(registry);
    RegisterHandler<BoxCollider2DSnapshotHandler>(registry);
    RegisterHandler<CircleCollider2DSnapshotHandler>(registry);
    RegisterHandler<Rigidbody2DSnapshotHandler>(registry);
    RegisterHandler<TilemapMapSourceSnapshotHandler>(registry);
    RegisterHandler<Character3DAnimFsmSnapshotHandler>(registry);
    RegisterHandler<AttachmentSocketSnapshotHandler>(registry);
    RegisterHandler<AnimationEventReceiverSnapshotHandler>(registry);
    RegisterHandler<AnimationEventVfxSnapshotHandler>(registry);
    RegisterHandler<DamageableSnapshotHandler>(registry);
    RegisterHandler<CombatHurtFlash3DSnapshotHandler>(registry);
    RegisterHandler<InteractableSnapshotHandler>(registry);
    RegisterHandler<PickupSnapshotHandler>(registry);
    RegisterHandler<GameplayTeamSnapshotHandler>(registry);
    RegisterHandler<Hurtbox3DSnapshotHandler>(registry);
    RegisterHandler<PhysicsLayer3DSnapshotHandler>(registry);
    RegisterHandler<BillboardSnapshotHandler>(registry);
    RegisterHandler<AudioListenerSnapshotHandler>(registry);
    RegisterHandler<CameraFollow3DSnapshotHandler>(registry);
    RegisterHandler<SpringArm3DSnapshotHandler>(registry);
    RegisterHandler<DecalProjectorSnapshotHandler>(registry);
    RegisterHandler<AiAgentSnapshotHandler>(registry);
    RegisterHandler<NavMeshAgentSnapshotHandler>(registry);
    RegisterHandler<PerceptionSensorSnapshotHandler>(registry);
}

}  // namespace Spark
