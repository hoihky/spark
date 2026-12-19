#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"

#include "afire/animation/Skeleton.hpp"
#include "afire/core/Utility.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/scene/mesh/SkinnedMesh.hpp"

namespace Afire {

SkinnedMeshComponent::SkinnedMeshComponent(SharedPtr<SkinnedMesh> inMesh) : mesh(MoveTemp(inMesh)) {}

void SkinnedMeshComponent::OnSignal(GameObject& /*owner*/, SignalId /*id*/, const SignalPayload& /*payload*/) {
}

void SkinnedMeshComponent::SetMesh(SharedPtr<SkinnedMesh> m) {
    mesh = MoveTemp(m);
    GameObject* o = GetOwner();
    if (o != nullptr) {
        o->EmitSignal(SignalId::MeshDirty, SignalPayload{}, this);
    }
}

void SkinnedMeshComponent::SetSkeleton(SharedPtr<Skeleton> sk) {
    skeleton = MoveTemp(sk);
    GameObject* o = GetOwner();
    if (o != nullptr) {
        o->EmitSignal(SignalId::MeshDirty, SignalPayload{}, this);
    }
}

}  // namespace Afire
