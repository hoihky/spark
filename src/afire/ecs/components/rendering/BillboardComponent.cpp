#include "afire/ecs/components/rendering/BillboardComponent.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/engine/IEngineContext.hpp"
#include "afire/math/Constants.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/scene/camera/Camera.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <cmath>

namespace Afire {

void BillboardComponent::OnUpdate(
        const FrameTiming& /*timing*/,
        GameObject& owner,
        IEngineContext& context) {
    if (!enabled) {
        return;
    }
    TransformComponent* tr = owner.GetComponent<TransformComponent>();
    if (tr == nullptr) {
        return;
    }
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    SceneCameraMatrices cam{};
    if (!TryBuildSceneCameraMatrices(owner.GetWorld(), static_cast<float>(fbW), static_cast<float>(fbH), cam)) {
        return;
    }
    const Vector3 camPos = cam.positionWorld;
    const Matrix4& worldM = owner.GetWorldMatrix();
    const Vector3 ownerPos{worldM.m[12], worldM.m[13], worldM.m[14]};
    Vector3 toCam = camPos - ownerPos;
    if (mode == BillboardMode::YAxisLocked) {
        toCam.y = 0.0F;
    }
    const float len2 = toCam.LengthSquared();
    if (len2 <= Epsilon) {
        return;
    }
    toCam = toCam * (1.0F / std::sqrt(len2));

    if (mode == BillboardMode::YAxisLocked) {
        const float yaw = std::atan2(toCam.x, toCam.z);
        tr->SetRotation(Quaternion::FromAxisAngle(Vector3::UnitY, yaw));
        return;
    }

    tr->SetRotation(Quaternion::FromShortestArc(Vector3{0.0F, 0.0F, 1.0F}, toCam));
}

}  // namespace Afire
