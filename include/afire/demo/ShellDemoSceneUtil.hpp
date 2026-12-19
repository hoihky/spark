#pragma once

#include "afire/math/Matrix4.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/engine/SceneRenderParams.hpp"
#include "afire/core/Array.hpp"
#include "afire/scene/submit/LitSceneSubmitOptions.hpp"

namespace Afire {

class DemoHelpHud;
class GameObject;
class GameWorld;
class IEngineContext;

/** Loads Roboto UI fonts into <c>world</c> for demo HUD / portable GUI text. */
void MountUiFont(GameWorld& world);

void SetSkinnedMeshesUnderRootActive(GameObject& root, bool active) noexcept;

void DemoSubmitLitSceneWithHud(
        GameWorld& world,
        IEngineContext& context,
        const Matrix4& viewProjection,
        const Vector3& cameraPositionWorld,
        LitSceneSubmitOptions options,
        DemoHelpHud& helpHud);

Quaternion QuaternionFromRotationColumns(
        const Vector3& col0, const Vector3& col1, const Vector3& col2) noexcept;

int DrawSortKey(const SceneDrawItem& it);

void StableSortDrawItems(Array<SceneDrawItem>& items);

[[nodiscard]] bool TerrainScreenToWorldRay(
        int fbW,
        int fbH,
        float px,
        float py,
        const Matrix4& invViewProj,
        Vector3& outOrigin,
        Vector3& outDir);

}  // namespace Afire
