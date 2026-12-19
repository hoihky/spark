#pragma once

#include "afire/core/Array.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameComponent.hpp"
#include "afire/math/Vector3.hpp"

namespace Afire {

/** Maps a sprite animation marker name to a VFX asset played at the owner's world position. */
struct SpriteAnimationEventVfxBinding {
    Utf8String eventName;
    Utf8String vfxAssetKey;
};

/**
 * Listens for <c>SignalId::SpriteAnimationEvent</c> and queues matching VFX (Strategy per binding).
 * Pair with <c>SpriteAnimationEventReceiverComponent</c> on the same entity.
 */
class SpriteAnimationEventVfxComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::SpriteAnimationEventVfx;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] const Array<SpriteAnimationEventVfxBinding>& GetBindings() const noexcept { return bindings; }
    Array<SpriteAnimationEventVfxBinding>& GetBindings() noexcept { return bindings; }

    void ClearBindings() noexcept { bindings.Clear(); }
    void AddBinding(const char* eventName, const char* vfxAssetKey);

    void SetWorldOffset(const Vector3& offset) noexcept { worldOffset = offset; }
    [[nodiscard]] const Vector3& GetWorldOffset() const noexcept { return worldOffset; }

    void OnSignal(GameObject& owner, SignalId id, const SignalPayload& payload) override;

private:
    Array<SpriteAnimationEventVfxBinding> bindings{};
    Vector3 worldOffset{};
};

}  // namespace Afire
