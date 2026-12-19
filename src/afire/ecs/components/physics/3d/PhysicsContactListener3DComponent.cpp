#include "afire/ecs/components/physics/3d/PhysicsContactListener3DComponent.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/Signal.hpp"

namespace Afire {

void PhysicsContactListener3DComponent::OnSignal(
        GameObject& owner,
        const SignalId id,
        const SignalPayload& payload) {
    if (id != SignalId::Physics3DContact || payload.ptr == nullptr) {
        return;
    }
    const PhysicsContactReport3D* report = static_cast<const PhysicsContactReport3D*>(payload.ptr);
    if (report->dynamicObject != &owner) {
        return;
    }
    DeliverContact(*report);
}

}  // namespace Afire
