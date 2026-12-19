#pragma once

#include "afire/ecs/GameComponent.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Transform.hpp"
#include "afire/math/Vector3.hpp"

namespace Afire {

class GameObject;

/** Local TRS; changes emit SignalId::TransformChanged to sibling components. */
class TransformComponent final : public GameComponent {
public:
    static constexpr ComponentKind TypeKind = ComponentKind::Transform;

    [[nodiscard]] ComponentKind Kind() const noexcept override { return TypeKind; }

    [[nodiscard]] const Transform& GetLocalTransform() const noexcept { return local; }

    void SetLocalTransform(const Transform& t);
    void SetTranslation(const Vector3& v);
    void SetRotation(const Quaternion& q);
    void SetScale(const Vector3& s);
    void SetUniformScale(float s);

private:
    void NotifyTransformChanged();

    Transform local;
};

}  // namespace Afire
