#pragma once

#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/camera/Camera2DComponent.hpp"
#include "afire/ecs/components/camera/CameraComponent.hpp"
#include "afire/ecs/components/lighting/DirectionalLightComponent.hpp"
#include "afire/ecs/components/world/SceneSpatialPolicyComponent.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/MeshLodComponent.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/lod/MeshLodSubmit.hpp"
#include "afire/ecs/components/lighting/PointLightComponent.hpp"
#include "afire/ecs/components/lighting/SpotLightComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/components/rendering/TextOverlayComponent.hpp"
#include "afire/ecs/components/ui/UiCanvasComponent.hpp"
#include "afire/ecs/components/rendering/ParticleEmitterComponent.hpp"
#include "afire/ecs/components/rendering/SkyComponent.hpp"
#include "afire/ecs/components/water/WaterBodyComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/core/SceneDrawableFrustumSink.hpp"
#include "afire/scene/query/SceneQuery3D.hpp"
#include "afire/scene/query/SceneRaycast.hpp"

namespace Afire {

/**
 * Scene container: owns the GameWorld (ECS + assets) and helpers to traverse drawable objects.
 */
class Scene {
public:
    [[nodiscard]] GameWorld& GetWorld() noexcept { return world; }
    [[nodiscard]] const GameWorld& GetWorld() const noexcept { return world; }

    /** First active object with the given tag (delegates to <c>WorldQuery</c>). */
    [[nodiscard]] GameObject* FindWithTag(const char* tag) const {
        return world.QueryObjects().FindWithTag(tag);
    }

    /** First active object on the given gameplay layer. */
    [[nodiscard]] GameObject* FindWithLayer(const LayerId layer) const {
        return world.QueryObjects().FindWithLayer(layer);
    }

    /** Appends active objects whose layer is contained in <c>mask</c>. */
    [[nodiscard]] std::size_t CollectWithLayerMask(const LayerMask mask, Array<GameObject*>& out) const {
        return world.QueryObjects().CollectWithLayerMask(mask, out);
    }

    /** Frustum / spatial traversal mode for ForEach*InViewFrustum (default None = legacy full scene visit). */
    void SetSpatialPartitionKind(ScenePartitionKind k) noexcept { sceneSpatialPartitionKind = k; }
    [[nodiscard]] ScenePartitionKind GetSpatialPartitionKind() const noexcept { return sceneSpatialPartitionKind; }

    /**
     * Copies partition kind from the first GameObject that has a SceneSpatialPolicyComponent (if any).
     * Call from your frame loop when designers drive culling mode from ECS.
     */
    /** Short alias for <c>ApplySpatialPolicyFromFirstMatchingObject</c>. */
    void ApplySpatialPolicy() noexcept { ApplySpatialPolicyFromFirstMatchingObject(); }

    void ApplySpatialPolicyFromFirstMatchingObject() noexcept {
        bool found = false;
        world.Entities().ForEachActive([this, &found](GameObject* o) {
            if (found || o == nullptr) {
                return;
            }
            if (const SceneSpatialPolicyComponent* p = o->GetComponent<SceneSpatialPolicyComponent>()) {
                sceneSpatialPartitionKind = p->GetPartitionKind();
                found = true;
            }
        });
    }

    /**
     * Same callback shape as ForEachDrawable, but only invokes objects whose world mesh AABB intersects
     * the view frustum from `viewProjection` (proj * view, column-major). Uses GetSpatialPartitionKind().
     */
    template<typename Fn>
    void ForEachDrawableInViewFrustum(const Matrix4& viewProjection, Fn&& fn) const {
        if (sceneSpatialPartitionKind == ScenePartitionKind::None) {
            ForEachDrawable(std::forward<Fn>(fn));
            return;
        }
        struct LocalSink final : DrawableFrustumSink {
            Fn& f;
            explicit LocalSink(Fn& inF) noexcept : f(inF) {}
            void OnDrawable(GameObject* object,
                    const MeshComponent& mesh,
                    const MaterialComponent* material,
                    const Matrix4& worldMatrix) override {
                f(object, mesh, material, worldMatrix);
            }
        } sink{fn};
        DispatchDrawableFrustumCull(*this, viewProjection, sceneSpatialPartitionKind, sink);
    }

    template<typename Fn>
    void ForEachSkinnedDrawableInViewFrustum(const Matrix4& viewProjection, Fn&& fn) const {
        if (sceneSpatialPartitionKind == ScenePartitionKind::None) {
            ForEachSkinnedDrawable(std::forward<Fn>(fn));
            return;
        }
        struct LocalSink final : SkinnedDrawableFrustumSink {
            Fn& f;
            explicit LocalSink(Fn& inF) noexcept : f(inF) {}
            void OnSkinnedDrawable(GameObject* object,
                    const SkinnedMeshComponent& skinned,
                    const MaterialComponent* material,
                    const AnimatorComponent* animator,
                    const Matrix4& worldMatrix) override {
                f(object, skinned, material, animator, worldMatrix);
            }
        } sink{fn};
        DispatchSkinnedDrawableFrustumCull(*this, viewProjection, sceneSpatialPartitionKind, sink);
    }

    /**
     * Invokes fn(gameObject, meshComponent, materialOrNull, worldMatrix) for every object that has a
     * MeshComponent with a non-null mesh. MaterialComponent is optional (textures / tint).
     */
    template<typename Fn>
    void ForEachDrawable(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const MeshComponent* mc = o->GetComponent<MeshComponent>();
            if (mc == nullptr || !mc->GetMesh()) {
                return;
            }
            const MaterialComponent* mat = o->GetComponent<MaterialComponent>();
            const Matrix4 worldMatrix = o->GetWorldMatrix();
            fn(o, *mc, mat, worldMatrix);
        });
    }

    /**
     * Like ForEachDrawable, but applies {@link MeshLodComponent} distance selection at submit.
     * Callback receives the resolved LOD drawable (mesh slot, custom mesh, culled flag, palette stride).
     */
    template<typename Fn>
    void ForEachDrawableLod(const Vector3& cameraPositionWorld, Fn&& fn) const {
        world.Entities().ForEachActive([&fn, &cameraPositionWorld](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const MeshComponent* mc = o->GetComponent<MeshComponent>();
            if (mc == nullptr) {
                return;
            }
            if (!mc->GetMesh() && mc->GetSlot() == SceneMeshSlot::Custom) {
                return;
            }
            const MaterialComponent* mat = o->GetComponent<MaterialComponent>();
            const Matrix4 worldMatrix = o->GetWorldMatrix();
            MeshLodComponent* lod = o->GetComponent<MeshLodComponent>();
            const MeshLodResolvedDraw resolved =
                    MeshLodResolveRigidDraw(*mc, lod, cameraPositionWorld, worldMatrix);
            if (resolved.culled) {
                return;
            }
            fn(o, *mc, mat, worldMatrix, resolved);
        });
    }

    template<typename Fn>
    void ForEachDrawableLodInViewFrustum(
            const Matrix4& viewProjection,
            const Vector3& cameraPositionWorld,
            Fn&& fn) const {
        if (sceneSpatialPartitionKind == ScenePartitionKind::None) {
            ForEachDrawableLod(cameraPositionWorld, std::forward<Fn>(fn));
            return;
        }
        struct LocalSink final : DrawableFrustumSink {
            Fn& f;
            Vector3 cameraPos;
            explicit LocalSink(Fn& inF, const Vector3& cam) noexcept : f(inF), cameraPos(cam) {}
            void OnDrawable(GameObject* object,
                    const MeshComponent& mesh,
                    const MaterialComponent* material,
                    const Matrix4& worldMatrix) override {
                MeshLodComponent* lod =
                        object != nullptr ? object->GetComponent<MeshLodComponent>() : nullptr;
                const MeshLodResolvedDraw resolved =
                        MeshLodResolveRigidDraw(mesh, lod, cameraPos, worldMatrix);
                if (resolved.culled) {
                    return;
                }
                f(object, mesh, material, worldMatrix, resolved);
            }
        } sink{fn, cameraPositionWorld};
        DispatchDrawableFrustumCull(*this, viewProjection, sceneSpatialPartitionKind, sink);
    }

    /**
     * Skinned draws: SkinnedMeshComponent + optional MaterialComponent; animator supplies skeleton sampling.
     * Caller should sample AnimatorComponent + skeleton into joint palette when building SceneDrawItem.
     */
    template<typename Fn>
    void ForEachSkinnedDrawable(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const SkinnedMeshComponent* smc = o->GetComponent<SkinnedMeshComponent>();
            if (smc == nullptr || !smc->GetMesh()) {
                return;
            }
            const MaterialComponent* mat = o->GetComponent<MaterialComponent>();
            const AnimatorComponent* anim = o->GetComponent<AnimatorComponent>();
            const Matrix4 worldMatrix = o->GetWorldMatrix();
            fn(o, *smc, mat, anim, worldMatrix);
        });
    }

    template<typename Fn>
    void ForEachSkinnedDrawableLod(const Vector3& cameraPositionWorld, Fn&& fn) const {
        world.Entities().ForEachActive([&fn, &cameraPositionWorld](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const SkinnedMeshComponent* smc = o->GetComponent<SkinnedMeshComponent>();
            if (smc == nullptr || !smc->GetMesh()) {
                return;
            }
            const MaterialComponent* mat = o->GetComponent<MaterialComponent>();
            const AnimatorComponent* anim = o->GetComponent<AnimatorComponent>();
            const Matrix4 worldMatrix = o->GetWorldMatrix();
            MeshLodComponent* lod = o->GetComponent<MeshLodComponent>();
            const MeshLodResolvedDraw resolved =
                    MeshLodResolveSkinnedDraw(*smc, lod, cameraPositionWorld, worldMatrix);
            if (resolved.culled || !resolved.skinnedMesh) {
                return;
            }
            fn(o, *smc, mat, anim, worldMatrix, resolved);
        });
    }

    template<typename Fn>
    void ForEachSkinnedDrawableLodInViewFrustum(
            const Matrix4& viewProjection,
            const Vector3& cameraPositionWorld,
            Fn&& fn) const {
        if (sceneSpatialPartitionKind == ScenePartitionKind::None) {
            ForEachSkinnedDrawableLod(cameraPositionWorld, std::forward<Fn>(fn));
            return;
        }
        struct LocalSink final : SkinnedDrawableFrustumSink {
            Fn& f;
            Vector3 cameraPos;
            explicit LocalSink(Fn& inF, const Vector3& cam) noexcept : f(inF), cameraPos(cam) {}
            void OnSkinnedDrawable(GameObject* object,
                    const SkinnedMeshComponent& skinned,
                    const MaterialComponent* material,
                    const AnimatorComponent* animator,
                    const Matrix4& worldMatrix) override {
                MeshLodComponent* lod =
                        object != nullptr ? object->GetComponent<MeshLodComponent>() : nullptr;
                const MeshLodResolvedDraw resolved =
                        MeshLodResolveSkinnedDraw(skinned, lod, cameraPos, worldMatrix);
                if (resolved.culled || !resolved.skinnedMesh) {
                    return;
                }
                f(object, skinned, material, animator, worldMatrix, resolved);
            }
        } sink{fn, cameraPositionWorld};
        DispatchSkinnedDrawableFrustumCull(*this, viewProjection, sceneSpatialPartitionKind, sink);
    }

    /**
     * Invokes fn(pointLightComponent, worldMatrix) for every object with an enabled PointLightComponent.
     * World translation is taken from worldMatrix (column 3); use when building SceneRenderParams::pointLights.
     */
    template<typename Fn>
    void ForEachPointLight(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const PointLightComponent* pl = o->GetComponent<PointLightComponent>();
            if (pl == nullptr || !pl->IsEnabled()) {
                return;
            }
            fn(*pl, o->GetWorldMatrix());
        });
    }

    /** Invokes fn(spotLightComponent, worldMatrix) for every object with an enabled SpotLightComponent. */
    template<typename Fn>
    void ForEachSpotLight(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const SpotLightComponent* sl = o->GetComponent<SpotLightComponent>();
            if (sl == nullptr || !sl->IsEnabled()) {
                return;
            }
            fn(*sl, o->GetWorldMatrix());
        });
    }

    /** Invokes fn(directionalLightComponent, worldMatrix) for every enabled DirectionalLightComponent. */
    template<typename Fn>
    void ForEachDirectionalLight(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const DirectionalLightComponent* dl = o->GetComponent<DirectionalLightComponent>();
            if (dl == nullptr || !dl->IsEnabled()) {
                return;
            }
            fn(*dl, o->GetWorldMatrix());
        });
    }

    /** Invokes fn(cameraComponent, worldMatrix) for every object with an enabled CameraComponent. */
    template<typename Fn>
    void ForEachCamera(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const CameraComponent* cam = o->GetComponent<CameraComponent>();
            if (cam == nullptr || !cam->IsEnabled()) {
                return;
            }
            fn(*cam, o->GetWorldMatrix());
        });
    }

    /** Invokes fn(camera2dComponent, worldMatrix) for every object with an enabled Camera2DComponent. */
    template<typename Fn>
    void ForEachCamera2D(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const Camera2DComponent* cam = o->GetComponent<Camera2DComponent>();
            if (cam == nullptr || !cam->IsEnabled()) {
                return;
            }
            fn(*cam, o->GetWorldMatrix());
        });
    }

    /** Screen-space text overlays (TextOverlayComponent). */
    template<typename Fn>
    void ForEachTextOverlay(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const TextOverlayComponent* tc = o->GetComponent<TextOverlayComponent>();
            if (tc == nullptr || !tc->IsVisible()) {
                return;
            }
            fn(*tc);
        });
    }

    /**
     * Sky environment: SkyComponent + MeshComponent + optional MaterialComponent (texture).
     * Typical: one active sky per scene; sort sky before opaque so geometry can overdraw sky without depth ties.
     */
    template<typename Fn>
    void ForEachSky(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const SkyComponent* sky = o->GetComponent<SkyComponent>();
            if (sky == nullptr || !sky->IsSkyEnabled()) {
                return;
            }
            const MeshComponent* mesh = o->GetComponent<MeshComponent>();
            if (mesh == nullptr || !mesh->GetMesh()) {
                return;
            }
            const MaterialComponent* mat = o->GetComponent<MaterialComponent>();
            fn(*o, *sky, *mesh, mat, o->GetWorldMatrix());
        });
    }

    /**
     * WaterBodyComponent + MeshComponent (+ optional MaterialComponent).
     * Used by scene submit to fill <c>SceneRenderParams::waterDraws</c>.
     */
    template<typename Fn>
    void ForEachWaterBody(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const WaterBodyComponent* water = o->GetComponent<WaterBodyComponent>();
            if (water == nullptr) {
                return;
            }
            const MeshComponent* mesh = o->GetComponent<MeshComponent>();
            if (mesh == nullptr || !mesh->GetMesh()) {
                return;
            }
            const MaterialComponent* mat = o->GetComponent<MaterialComponent>();
            fn(*o, *water, *mesh, mat, o->GetWorldMatrix());
        });
    }

    /** Same callback as <c>ForEachWaterBody</c>, filtered by the view frustum. */
    template<typename Fn>
    void ForEachWaterBodyInViewFrustum(const Matrix4& viewProjection, Fn&& fn) const {
        struct LocalSink final : DrawableFrustumSink {
            Fn& f;
            explicit LocalSink(Fn& inF) noexcept : f(inF) {}
            void OnDrawable(GameObject* object,
                    const MeshComponent& mesh,
                    const MaterialComponent* material,
                    const Matrix4& worldMatrix) override {
                const WaterBodyComponent* water = object->GetComponent<WaterBodyComponent>();
                if (water == nullptr) {
                    return;
                }
                f(*object, *water, mesh, material, worldMatrix);
            }
        } sink{fn};
        DispatchWaterBodyFrustumCull(*this, viewProjection, sceneSpatialPartitionKind, sink);
    }

    /**
     * ParticleEmitterComponent on enabled objects. Use when building SceneRenderParams::particles
     * (after GameWorld::UpdateGameObjects so simulation is current).
     */
    template<typename Fn>
    void ForEachParticleEmitter(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const ParticleEmitterComponent* pe = o->GetComponent<ParticleEmitterComponent>();
            if (pe == nullptr || !pe->IsEmitterEnabled()) {
                return;
            }
            fn(*pe, o->GetWorldMatrix());
        });
    }

    /** UI roots (<c>UiCanvasComponent</c>); use with <c>ProcessUiCanvasesInput</c> / <c>PaintUiCanvases</c>. */
    template<typename Fn>
    void ForEachUiCanvas(Fn&& fn) const {
        world.Entities().ForEachActive([&fn](GameObject* o) {
            if (o == nullptr) {
                return;
            }
            const UiCanvasComponent* gc = o->GetComponent<UiCanvasComponent>();
            if (gc == nullptr || !gc->IsCanvasEnabled()) {
                return;
            }
            fn(*gc);
        });
    }

    /**
     * CPU mesh pick against rigid and skinned drawables (bind pose for skinned).
     * Returns the nearest hit along the ray in [tMin, tMax].
     */
    [[nodiscard]] bool RaycastPick(
            const SceneRay& ray,
            SceneRaycastHit& outHit,
            const SceneRaycastOptions& options = {}) const;

    /**
     * Unified closest-hit raycast: mesh pick + optional physics bodies.
     * When <c>physicsQueries</c> is null, behaves like <c>RaycastPick</c>.
     */
    [[nodiscard]] bool Raycast(
            const SceneRay& ray,
            SceneRaycastHit& outHit,
            PhysicsQueryWorld3D* physicsQueries,
            const SceneRaycastOptions& sceneOptions = {},
            const PhysicsQueryFilter3D& physicsFilter = {},
            GameObject* ignoreDynamic = nullptr);

    /**
     * Unified sphere overlap across mesh AABBs and optional physics bodies.
     * Clears <c>outObjects</c> then appends unique owners.
     */
    void OverlapSphere(
            const Vector3& center,
            float radius,
            Array<GameObject*>& outObjects,
            PhysicsQueryWorld3D* physicsQueries,
            const SceneOverlapOptions& options = {},
            const PhysicsQueryFilter3D& physicsFilter = {},
            GameObject* ignoreDynamic = nullptr);

private:
    GameWorld world;
    ScenePartitionKind sceneSpatialPartitionKind = ScenePartitionKind::None;
};

}  // namespace Afire
