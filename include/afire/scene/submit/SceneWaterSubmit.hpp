#pragma once

#include "afire/core/Array.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/submit/detail/SceneSubmitDetail.hpp"

namespace Afire {

class GameObject;
class GameWorld;
class MaterialComponent;
class Mesh;
class MeshComponent;
class MultiMaterialComponent;
class Scene;
class WaterBodyComponent;

/** Collects visible water bodies into <c>SceneRenderParams::waterDraws</c>. */
class SceneWaterSubmit final {
public:
    void SubmitFromWorld(
            GameWorld& world,
            const Matrix4& viewProjection,
            const Vector3& cameraPositionWorld,
            SceneRenderParams& params,
            const SceneSubmitDetail::FindSceneTextureFn& findOrAddTexture,
            const Scene* sceneForCulling = nullptr);

private:
    void PushMeshDraws(
            Array<SceneWaterDraw>& outDraws,
            SceneDrawItem baseItem,
            const Mesh& mesh,
            const MaterialComponent* mat,
            const MultiMaterialComponent* multiMat,
            SceneRenderParams& params,
            const SceneSubmitDetail::FindSceneTextureFn& findOrAddTexture,
            float sortDepth,
            float waveTimeSeconds,
            const WaterWaveSettings& waveSettings,
            float waterLevelY,
            const Vector3& deepColor,
            float absorption,
            float foamStrength,
            float detailNormalStrength,
            float shorelineFoamStrength,
            float shorelineFoamMaxDepth,
            Vector2 waterTileAnchorXZ,
            const WaterScreenSpaceReflectionSettings& ssrSettings) const;

    void AppendBodyDraw(
            GameObject& owner,
            const WaterBodyComponent& water,
            const MeshComponent& mesh,
            const MaterialComponent* mat,
            const Matrix4& worldM,
            SceneRenderParams& params,
            const SceneSubmitDetail::FindSceneTextureFn& findOrAddTexture,
            const Vector3& cameraPositionWorld) const;
};

}  // namespace Afire
