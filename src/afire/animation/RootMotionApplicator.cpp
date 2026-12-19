#include "afire/animation/IRootMotionApplicator.hpp"

#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/GameObject.hpp"

namespace Afire {

void TransformRootMotionApplicator::Apply(GameObject& target, const Vector3& worldDelta) {
    TransformComponent* transform = target.GetComponent<TransformComponent>();
    if (transform == nullptr) {
        return;
    }
    const Vector3 pos = transform->GetLocalTransform().translation;
    transform->SetTranslation(pos + worldDelta);
}

}  // namespace Afire
