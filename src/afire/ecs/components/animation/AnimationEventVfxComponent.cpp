#include "afire/ecs/components/animation/AnimationEventVfxComponent.hpp"

#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/Signal.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/vfx/VfxSubsystem.hpp"

#include <cstring>

namespace Afire {

void AnimationEventVfxComponent::AddBinding(const char* const eventName, const char* const vfxAssetKey) {
    AnimationEventVfxBinding binding{};
    binding.eventName = Utf8String(eventName != nullptr ? eventName : "");
    binding.vfxAssetKey = Utf8String(vfxAssetKey != nullptr ? vfxAssetKey : "");
    bindings.PushBack(MoveTemp(binding));
}

void AnimationEventVfxComponent::OnSignal(GameObject& owner, const SignalId id, const SignalPayload& payload) {
    if (id != SignalId::AnimationEvent || payload.ptr == nullptr || !owner.IsActiveInHierarchy()) {
        return;
    }
    const char* const eventName = static_cast<const char*>(payload.ptr);
    for (std::size_t i = 0; i < bindings.GetSize(); ++i) {
        const AnimationEventVfxBinding& binding = bindings[i];
        if (binding.eventName.IsEmpty() || binding.vfxAssetKey.IsEmpty()) {
            continue;
        }
        if (std::strcmp(binding.eventName.CStr(), eventName) != 0) {
            continue;
        }
        const Matrix4 wm = owner.GetWorldMatrix();
        Vector3 position{wm.m[12] + worldOffset.x, wm.m[13] + worldOffset.y, wm.m[14] + worldOffset.z};
        owner.GetWorld().GetVfxSubsystem().Queue(binding.vfxAssetKey.CStr(), position);
    }
}

}  // namespace Afire
