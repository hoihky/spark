#pragma once

#include "afire/core/Array.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/core/SceneDrawableFrustumSink.hpp"
#include "afire/scene/submit/SkinnedSceneDrawMaterialApplicator.hpp"
#include "afire/scene/submit/detail/SceneSubmitDetail.hpp"

namespace Afire {

class AnimatorComponent;
class GameObject;
class GameWorld;
class MaterialComponent;
class MeshComponent;
class SkinnedMeshComponent;
struct SceneDrawItem;

/** Rigid mesh frustum sink (sky, props, multi-submesh). */
class RigidDrawableSubmitCollector final : public DrawableFrustumSink {
public:
    RigidDrawableSubmitCollector(
            Array<SceneDrawItem>& drawList,
            SceneRenderParams& params,
            const SceneSubmitDetail::FindSceneTextureFn& findTexture,
            std::int32_t defaultShadowFlags,
            bool skiesSubmittedOutsideCull,
            const Vector3& cameraPositionWorld) noexcept;

    void OnDrawable(
            GameObject* object,
            const MeshComponent& mesh,
            const MaterialComponent* material,
            const Matrix4& worldMatrix) override;

private:
    Array<SceneDrawItem>& drawList;
    SceneRenderParams& params;
    SceneSubmitDetail::FindSceneTextureFn findTexture;
    std::int32_t defaultShadowFlags = 0;
    bool skiesSubmittedOutsideCull = false;
    Vector3 cameraPositionWorld{};
};

/** Skinned mesh frustum sink with joint palette resolve. */
class SkinnedDrawableSubmitCollector final : public SkinnedDrawableFrustumSink {
public:
    SkinnedDrawableSubmitCollector(
            GameWorld& world,
            Array<SceneDrawItem>& drawList,
            SceneRenderParams& params,
            const SceneSubmitDetail::FindSceneTextureFn& findTexture,
            std::int32_t defaultShadowFlags,
            const Vector3& cameraPositionWorld) noexcept;

    void OnSkinnedDrawable(GameObject* object,
            const SkinnedMeshComponent& skinned,
            const MaterialComponent* material,
            const AnimatorComponent* animator,
            const Matrix4& worldMatrix) override;

private:
    static void FillJointPalette(
            GameObject* owner,
            const Matrix4& ownerWorld,
            GameWorld& gameWorld,
            const SkinnedMeshComponent& mesh,
            const AnimatorComponent* animator,
            Array<Matrix4>& outPalette,
            std::uint32_t paletteUpdateStride);

    GameWorld& gameWorld;
    Array<SceneDrawItem>& drawList;
    SceneRenderParams& params;
    SkinnedSceneDrawMaterialApplicator materialApplicator;
    std::int32_t defaultShadowFlags = 0;
    Vector3 cameraPositionWorld{};
};

}  // namespace Afire