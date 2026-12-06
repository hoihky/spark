#pragma once

#include "spark/ecs/Signal.hpp"
#include "spark/engine/FrameTiming.hpp"

namespace Spark {

class GameObject;
class IEngineContext;

enum class ComponentKind : std::uint32_t {
    Unknown = 0,
    Transform,
    Mesh,
    Collision,
    Material,
    MultiMaterial,
    PointLight,
    SkinnedMesh,
    Animator,
    TextOverlay,
    UiCanvas,
    Sky,
    ParticleEmitter,
    VfxPlayer,
    Terrain,
    Sprite,
    Tilemap,
    TilemapCollider2D,
    BoxCollider2D,
    Rigidbody2D,
    CharacterController2D,
    OneWayPlatform2D,
    TriggerVolume2D,
    SpriteAnimator,
    CircleCollider2D,
    SpriteLighting2D,
    BlendMode,
    BoxCollider3D,
    SphereCollider3D,
    CapsuleCollider3D,
    Rigidbody3D,
    PhysicsMaterial3D,
    DistanceJoint3D,
    SceneSpatialPolicy,
    AiAgent,
    SoundCue,
    Sprite2DCharacterAnimFsm,
    Character3DAnimFsm,
    SpotLight,
    DirectionalLight,
    Camera,
    Camera2D,
    Camera2DRig,
    RenderLayer,
    SortingGroup,
    CharacterController3D,
    TriggerVolume3D,
    AudioListener,
    Billboard,
    AnimationEventReceiver,
    AnimationEventVfx,
    AnimationMeleeHit,
    RootMotion,
    AttachmentSocket,
    SkeletonDebugDraw,
    FootIk,
    AimIk,
    SkinnedAnimationBudget,
    CameraFollow3D,
    SpringArm3D,
    PolygonCollider2D,
    Health,
    Damageable,
    Interactable,
    Pickup,
    AnimationHitbox2D,
    Hurtbox2D,
    Hurtbox3D,
    Projectile2D,
    DamageZone2D,
    SpawnPoint2D,
    CameraBounds2D,
    ParallaxLayer,
    ScreenShake,
    SpriteAnimationEventReceiver,
    SpriteAnimationEventVfx,
    InputActionMap,
    PlayerInput,
    GameState,
    GameFlowTrigger,
    DecalProjector,
    PhysicsMaterial2D,
    MeshCollider3D,
    NavMeshAgent,
    GridNavAgent2D,
    GridPathFollower2D,
    GridNavTarget2D,
    PatrolPath,
    PerceptionSensor,
    AmbientZone,
    FogVolume,
    PostProcessVolume,
    ReflectionProbe,
    HingeJoint3D,
    SpringJoint3D,
    DistanceJoint2D,
    HingeJoint2D,
    TilemapGameplayGrid,
    TilemapTileAnimator,
    TilemapAutotile,
    TilemapObjectLayer,
    TilemapObjectSpawn,
    TilemapObjectGizmo,
    TilemapMapSource,
    TimeOfDayDriver,
    SpawnPoint,
    LevelPortal,
    LevelPresentation,
    EncounterMarker,
    HitscanWeapon3D,
    AmmoGrant3D,
    LastCheckpoint3D,
    CheckpointVolume3D,
    DamageZone3D,
    ShootingTarget3D,
    Projectile3D,
    Usable3D,
    WeaponPickup3D,
    WeaponLoadout3D,
    EnemySpawnPoint3D,
    ObjectiveMarker,
    GltfSceneSource,
    GltfInstanceNode,
    WaterBody,
    PointLight2D,
    FogOfWar2D,
    Scene2DCompositeView,
    WindEnvironment,
    FoliageInstancedMesh,
    GrassField,
    RigidMeshInstancedBatch,
    MeshLod,
    Character3DBody,
    Character3DVisual,
    AnimationLayerStack,
    PhysicsLayer3D,
    CombatHurtFlash3D,
    GameplayTeam,
    GameplayInventoryCollector,
    PhysicsContactListener3D,
    PhysicsAttachedBody3D,
    /** Managed/script hook: forwards sibling <c>OnSignal</c> dispatch to a C callback. */
    ScriptSignalListener,
};

/**
 * Typical <c>GameComponent::UpdatePriority</c> values (lower runs first).
 * <c>GameObject::UpdateComponents</c> stable-sorts siblings by priority each frame — add order on the
 * object does not affect tick order (e.g. <c>Character3DAnimFsmComponent</c> at 100 before
 * <c>AnimatorComponent</c> at 200).
 */
namespace ComponentUpdatePriority {
constexpr int AnimationDriver = 100;
constexpr int AnimatorPlayback = 200;
}  // namespace ComponentUpdatePriority

/**
 * Base of all components on a GameObject. Sibling components communicate via EmitSignal / OnSignal.
 * Simulation hooks: OnAttach, OnDetach, OnUpdate; rendering is usually driven by MeshComponent + Scene.
 */
class GameComponent {
public:
    GameComponent() = default;
    GameComponent(const GameComponent&) = delete;
    GameComponent& operator=(const GameComponent&) = delete;
    virtual ~GameComponent() = default;

    [[nodiscard]] virtual ComponentKind Kind() const noexcept = 0;

    virtual void OnAttach(GameObject& owner) { (void)owner; }
    virtual void OnDetach(GameObject& owner) { (void)owner; }
    virtual void OnUpdate(const FrameTiming& timing, GameObject& owner, IEngineContext& context) {
        (void)timing;
        (void)owner;
        (void)context;
    }
    virtual void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) {
        (void)owner;
        (void)id;
        (void)payload;
    }

    /**
     * Lower values run earlier in <c>GameObject::UpdateComponents</c> (default 0).
     * Animation drivers (e.g. FSM) should run before <c>AnimatorComponent</c> playback.
     */
    [[nodiscard]] virtual int UpdatePriority() const noexcept { return 0; }

    [[nodiscard]] GameObject* GetOwner() const noexcept { return owner; }

private:
    friend class GameObject;

    void InternalSetOwner(GameObject* o) noexcept { owner = o; }

    GameObject* owner = nullptr;
};

}  // namespace Spark
