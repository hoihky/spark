#include "spark/scene/submit/detail/SceneSubmitLighting.hpp"

#include "spark/ecs/GameObject.hpp"
#include "spark/scene/level/SceneInstanceSubmitFilter.hpp"
#include "spark/ecs/components/lighting/DirectionalLightComponent.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/core/GameWorld.hpp"

namespace Spark::SceneSubmitDetail {

void ApplyEcsDirectionalLight(GameWorld& world, SceneRenderParams& params) {
    bool applied = false;
    world.Entities().ForEachComponent<DirectionalLightComponent>(
            [&](GameObject* object, DirectionalLightComponent& directional) {
                if (applied || object == nullptr || !directional.IsEnabled()) {
                    return;
                }
                if (!SceneInstanceObjectVisible(
                            object,
                            params.submitSceneInstanceFilter,
                            params.submitIncludePersistentObjects)) {
                    return;
                }
                const Matrix4 worldMatrix = object->GetWorldMatrix();
                Vector3 towardLight = worldMatrix.TransformVector(Vector3{0.0F, 0.0F, 1.0F});
                if (towardLight.LengthSquared() < 1.0e-10F) {
                    towardLight = Vector3{0.0F, 1.0F, 0.0F};
                } else {
                    towardLight = towardLight.Normalized();
                }
                params.lightDirectionWorld = towardLight;
                params.lightColor = directional.GetColor();
                params.lightIntensity = directional.GetIntensity();
                params.directionalShadowsEnabled = directional.CastsShadow();
                applied = true;
            });
}

}  // namespace Spark::SceneSubmitDetail
