#pragma once

#include "afire/math/Matrix4.hpp"

namespace Afire {

/** One CPU-side rigid mesh instance (world transform) before GPU packing. */
class MeshInstanceRecord {
public:
    MeshInstanceRecord() = default;

    void SetModelMatrix(const Matrix4& worldFromLocal) noexcept { model = worldFromLocal; }
    [[nodiscard]] const Matrix4& GetModelMatrix() const noexcept { return model; }

private:
    Matrix4 model = Matrix4::Identity;
};

}  // namespace Afire