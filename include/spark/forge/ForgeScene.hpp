#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/Utf8String.hpp"
#include "spark/core/SharedPtr.hpp"
#include "spark/math/Quaternion.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/material/GltfMaterial.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"
#include "spark/scene/texture/Texture2D.hpp"

#include <cstdint>

namespace Spark {

struct ForgeMaterialCoat {
    Utf8String name;
    Vector3 color{1.0F, 1.0F, 1.0F};
    float metallic = 0.0F;
    float roughness = 0.5F;
    Vector3 emissive{0.0F, 0.0F, 0.0F};
    SharedPtr<Texture2D> albedo;
    /** Assets-relative path used for paint() allowlist / glTF image name. */
    Utf8String albedoRelPath;
};

struct ForgeBoneDesc {
    Utf8String name;
    Utf8String parentName;
    float length = 0.2F;
    Vector3 restTranslation{0.0F, 0.0F, 0.0F};
    Quaternion restRotation{Quaternion::Identity};
};

struct ForgeArmature {
    Array<ForgeBoneDesc> bones;
};

struct ForgePoseJoint {
    Utf8String boneName;
    Vector3 eulerDeg{0.0F, 0.0F, 0.0F};
};

struct ForgePose {
    Array<ForgePoseJoint> joints;
};

struct ForgeClipKey {
    int frame = 0;
    ForgePose pose{};
};

struct ForgeClip {
    Utf8String name;
    float fps = 30.0F;
    bool loop = true;
    Array<ForgeClipKey> keys;
};

enum class ForgeExportKind : std::uint8_t {
    None = 0,
    Rigid = 1,
    Skinned = 2,
};

/** Evaluated scene ready for glTF emit. */
struct ForgeScene {
    SharedPtr<Mesh> rigidMesh;
    SharedPtr<SkinnedMesh> skinnedMesh;
    ForgeMaterialCoat material{};
    ForgeArmature armature{};
    Array<ForgeClip> clips;
    ForgeExportKind exportKind = ForgeExportKind::None;
    Utf8String exportKey;
    Utf8String exportArmatureName;
    Array<Utf8String> exportClipNames;
};

}  // namespace Spark
