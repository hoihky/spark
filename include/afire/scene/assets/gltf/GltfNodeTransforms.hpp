#pragma once

#include "afire/math/Transform.hpp"

struct cgltf_node;

namespace Afire {

/** Converts glTF node local TRS / matrix into engine <c>Transform</c>. */
class GltfNodeTransforms {
public:
    [[nodiscard]] static Transform LocalTransform(const cgltf_node* node) noexcept;
};

}  // namespace Afire
