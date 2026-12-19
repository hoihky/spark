#include "afire/forge/ForgeEvaluator.hpp"

#include "afire/animation/Skeleton.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/forge/ForgeManifold.hpp"
#include "afire/forge/ForgeSdf.hpp"
#include "afire/forge/ForgeTextureResolver.hpp"
#include "afire/forge/ForgeUv.hpp"
#include "afire/math/Constants.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Quaternion.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/math/Vector4.hpp"
#include "afire/scene/mesh/Mesh.hpp"
#include "afire/scene/mesh/SkinnedMesh.hpp"

#include <cmath>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace Afire {
namespace {

enum class ValueKind : std::uint8_t {
    Nil = 0,
    Number,
    String,
    Bool,
    Vec3,
    Solid,
    Armature,
    Skinned,
    Pose,
    Clip,
    List,
};

struct SolidValue {
    SharedPtr<ForgeSdfNode> sdf;
    /** Analytical / fused triangle mesh when available (preferred over SDF extract). */
    SharedPtr<Mesh> mesh;
    ForgeMaterialCoat coat{};
    bool hasCsg = false;
    ForgeUvMode uvMode = ForgeUvMode::None;
};

struct EnvValue {
    ValueKind kind = ValueKind::Nil;
    double number = 0.0;
    bool boolean = false;
    Utf8String text;
    Vector3 vec3{0, 0, 0};
    SolidValue solid{};
    ForgeArmature armature{};
    SharedPtr<SkinnedMesh> skinned;
    ForgePose pose{};
    ForgeClip clip{};
    std::vector<EnvValue> list;
};

void TransformMeshInPlace(Mesh& mesh, const Matrix4& xform) {
    for (std::size_t i = 0; i < mesh.GetVertices().GetSize(); ++i) {
        auto& v = mesh.GetVertices()[i];
        const Vector4 wp = xform * Vector4(v.position.x, v.position.y, v.position.z, 1.0F);
        v.position = {wp.x, wp.y, wp.z};
        const Vector4 wn = xform * Vector4(v.normal.x, v.normal.y, v.normal.z, 0.0F);
        Vector3 nn{wn.x, wn.y, wn.z};
        v.normal = nn.LengthSquared() > 1.0e-10F ? nn.Normalized() : Vector3::UnitY;
    }
}

[[nodiscard]] Mesh ConcatMeshes(const Mesh& a, const Mesh& b) {
    Mesh out{Utf8String("forge_fuse")};
    for (std::size_t i = 0; i < a.GetVertices().GetSize(); ++i) {
        out.AddVertex(a.GetVertices()[i]);
    }
    for (std::size_t i = 0; i < a.GetIndices().GetSize(); ++i) {
        out.GetIndices().PushBack(a.GetIndices()[i]);
    }
    const auto base = static_cast<std::uint32_t>(out.GetVertices().GetSize());
    for (std::size_t i = 0; i < b.GetVertices().GetSize(); ++i) {
        out.AddVertex(b.GetVertices()[i]);
    }
    for (std::size_t i = 0; i < b.GetIndices().GetSize(); ++i) {
        out.GetIndices().PushBack(base + b.GetIndices()[i]);
    }
    MeshSubmesh sub{};
    sub.indexOffset = 0;
    sub.indexCount = static_cast<std::uint32_t>(out.GetIndices().GetSize());
    out.GetSubmeshes().PushBack(sub);
    return out;
}

[[nodiscard]] Mesh MeshFromSolid(const SolidValue& solid) {
    Mesh mesh{};
    if (solid.mesh) {
        mesh = *solid.mesh;
    } else if (!solid.sdf) {
        mesh = Mesh::CreateUnitCube();
    } else if (!solid.hasCsg) {
        const ForgeSdfNode& n = *solid.sdf;
        if (n.op == ForgeSdfOp::Box || n.op == ForgeSdfOp::Sphere || n.op == ForgeSdfOp::Cylinder ||
            n.op == ForgeSdfOp::Capsule || n.op == ForgeSdfOp::Cone || n.op == ForgeSdfOp::Prism) {
            mesh = MeshFromAnalyticalSdfLeaf(n);
        } else {
            mesh = MeshFromSdfTreeManifold(*solid.sdf);
        }
    } else {
        // carve / keep: Manifold mesh booleans (not SDF surface-nets).
        mesh = MeshFromSdfTreeManifold(*solid.sdf);
    }
    if (solid.uvMode != ForgeUvMode::None) {
        ApplyForgeUvProjection(mesh, solid.uvMode);
    }
    return mesh;
}

[[nodiscard]] SharedPtr<Mesh> EnsureSolidMesh(SolidValue& solid) {
    if (solid.mesh) {
        if (solid.uvMode != ForgeUvMode::None) {
            ApplyForgeUvProjection(*solid.mesh, solid.uvMode);
        }
        return solid.mesh;
    }
    solid.mesh = MakeShared<Mesh>(MeshFromSolid(solid));
    return solid.mesh;
}

bool AsNumber(const EnvValue& v, double& out) {
    if (v.kind == ValueKind::Number) {
        out = v.number;
        return true;
    }
    return false;
}

bool AsVec3(const EnvValue& v, Vector3& out) {
    if (v.kind == ValueKind::Vec3) {
        out = v.vec3;
        return true;
    }
    if (v.kind == ValueKind::List && v.list.size() >= 3 && v.list[0].kind == ValueKind::Number &&
        v.list[1].kind == ValueKind::Number && v.list[2].kind == ValueKind::Number) {
        out = {static_cast<float>(v.list[0].number),
               static_cast<float>(v.list[1].number),
               static_cast<float>(v.list[2].number)};
        return true;
    }
    return false;
}

class EvalContext {
public:
    ForgeScene* scene = nullptr;
    ForgeDiagnosticList* diags = nullptr;
    std::unordered_map<std::string, EnvValue> env;

    void Error(const ForgeAstNode& n, ForgeDiagCode code, const char* msg) {
        if (diags) {
            diags->Add(code, n.line, n.column, msg);
        }
    }

    [[nodiscard]] EnvValue Eval(const ForgeAstNode& node);
    [[nodiscard]] EnvValue EvalCall(const ForgeAstNode& call);
    [[nodiscard]] EnvValue EvalPipe(const ForgeAstNode& pipe);
    void EvalStmt(const ForgeAstNode& stmt);

    [[nodiscard]] EnvValue Arg(const ForgeAstNode& call, std::size_t positionalIndex, const char* name = nullptr);
    bool ArgNumber(
            const ForgeAstNode& call, std::size_t idx, const char* name, double& out, double fallback = 0.0);
};

EnvValue EvalContext::Arg(const ForgeAstNode& call, const std::size_t positionalIndex, const char* name) {
    // Named args live in call.keys parallel to call.children for Call/Pipe.
    // Pipe LHS is children[0] with an empty key (see ForgeParser).
    if (name != nullptr) {
        for (std::size_t i = 0; i < call.keys.GetSize() && i < call.children.GetSize(); ++i) {
            if (std::strcmp(call.keys[i].CStr(), name) == 0 && call.children[i]) {
                return Eval(*call.children[i]);
            }
        }
        // Legacy Pipe ASTs: keys were aligned to children[1..] (pre-LHS key slot).
        if (call.kind == ForgeAstKind::Pipe && call.children.GetSize() == call.keys.GetSize() + 1) {
            for (std::size_t i = 0; i < call.keys.GetSize(); ++i) {
                if (std::strcmp(call.keys[i].CStr(), name) == 0 && call.children[i + 1]) {
                    return Eval(*call.children[i + 1]);
                }
            }
        }
    }
    // Positional: skip named slots for Call; for Pipe child[0] is LHS.
    std::size_t pos = 0;
    const std::size_t start = (call.kind == ForgeAstKind::Pipe) ? 1 : 0;
    for (std::size_t i = start; i < call.children.GetSize(); ++i) {
        const bool named = i < call.keys.GetSize() && call.keys[i].CStr()[0] != '\0';
        if (named) {
            continue;
        }
        if (pos == positionalIndex && call.children[i]) {
            return Eval(*call.children[i]);
        }
        ++pos;
    }
    return {};
}

bool EvalContext::ArgNumber(
        const ForgeAstNode& call,
        const std::size_t idx,
        const char* name,
        double& out,
        const double fallback) {
    EnvValue v = Arg(call, idx, name);
    if (AsNumber(v, out)) {
        return true;
    }
    out = fallback;
    return false;
}

ForgeArmature MakeHumanoid() {
    // Rest translations are tuned for the Forge capsule humanoid (torso ~origin,
    // arms ~±0.38 @ y=0.25, legs ~y=-0.65). A previous Hips @ y=0.9 left all
    // limb verts nearest to Root, so Idle rotations never deformed the mesh.
    ForgeArmature arm{};
    auto add = [&](const char* name, const char* parent, float len, const Vector3& t) {
        ForgeBoneDesc b{};
        b.name = Utf8String(name);
        b.parentName = Utf8String(parent);
        b.length = len;
        b.restTranslation = t;
        arm.bones.PushBack(MoveTemp(b));
    };
    add("Root", "", 0.05F, {0, -0.15F, 0});
    add("Hips", "Root", 0.1F, {0, 0.05F, 0});
    add("Spine", "Hips", 0.18F, {0, 0.18F, 0});
    add("Chest", "Spine", 0.16F, {0, 0.2F, 0});
    add("Neck", "Chest", 0.08F, {0, 0.16F, 0});
    add("Head", "Neck", 0.12F, {0, 0.12F, 0});
    add("LeftUpperArm", "Chest", 0.28F, {-0.28F, 0.08F, 0});
    add("LeftLowerArm", "LeftUpperArm", 0.26F, {-0.28F, 0, 0});
    add("RightUpperArm", "Chest", 0.28F, {0.28F, 0.08F, 0});
    add("RightLowerArm", "RightUpperArm", 0.26F, {0.28F, 0, 0});
    add("LeftUpperLeg", "Hips", 0.32F, {-0.1F, -0.12F, 0});
    add("LeftLowerLeg", "LeftUpperLeg", 0.32F, {0, -0.35F, 0});
    add("RightUpperLeg", "Hips", 0.32F, {0.1F, -0.12F, 0});
    add("RightLowerLeg", "RightUpperLeg", 0.32F, {0, -0.35F, 0});
    return arm;
}

[[nodiscard]] SharedPtr<SkinnedMesh> BindDistance(
        const Mesh& mesh,
        const ForgeArmature& arm,
        const float radius) {
    auto skinned = MakeShared<SkinnedMesh>(Utf8String("forge_skinned"));
    SkinnedMesh::AppendRigidMeshAsSkinned(mesh, *skinned);

    // Bone world positions from rest translations (simple chain accumulation).
    std::vector<Vector3> bonePos(arm.bones.GetSize(), Vector3::Zero);
    std::vector<int> parentIdx(arm.bones.GetSize(), -1);
    for (std::size_t i = 0; i < arm.bones.GetSize(); ++i) {
        parentIdx[i] = -1;
        for (std::size_t j = 0; j < arm.bones.GetSize(); ++j) {
            if (std::strcmp(arm.bones[j].name.CStr(), arm.bones[i].parentName.CStr()) == 0) {
                parentIdx[i] = static_cast<int>(j);
                break;
            }
        }
    }
    for (std::size_t pass = 0; pass < arm.bones.GetSize(); ++pass) {
        for (std::size_t i = 0; i < arm.bones.GetSize(); ++i) {
            if (parentIdx[i] < 0) {
                bonePos[i] = arm.bones[i].restTranslation;
            } else {
                bonePos[i] = bonePos[static_cast<std::size_t>(parentIdx[i])] + arm.bones[i].restTranslation;
            }
        }
    }

    const float r = std::max(0.05F, radius);
    for (std::size_t vi = 0; vi < skinned->GetVertices().GetSize(); ++vi) {
        auto& v = skinned->GetVertices()[vi];
        float best[4] = {1.0e9F, 1.0e9F, 1.0e9F, 1.0e9F};
        std::uint32_t joints[4] = {0, 0, 0, 0};
        for (std::size_t bi = 0; bi < arm.bones.GetSize() && bi < Skeleton::MaxJoints; ++bi) {
            const Vector3 d = v.position - bonePos[bi];
            const float dist = d.Length();
            for (int k = 0; k < 4; ++k) {
                if (dist < best[k]) {
                    for (int s = 3; s > k; --s) {
                        best[s] = best[s - 1];
                        joints[s] = joints[s - 1];
                    }
                    best[k] = dist;
                    joints[k] = static_cast<std::uint32_t>(bi);
                    break;
                }
            }
        }
        float wsum = 0.0F;
        float weights[4]{};
        for (int k = 0; k < 4; ++k) {
            weights[k] = std::exp(-best[k] / r);
            wsum += weights[k];
        }
        if (wsum < 1.0e-8F) {
            weights[0] = 1.0F;
            wsum = 1.0F;
        }
        for (int k = 0; k < 4; ++k) {
            v.joints[k] = joints[k];
            v.weights[k] = weights[k] / wsum;
        }
    }
    return skinned;
}

EnvValue EvalContext::Eval(const ForgeAstNode& node) {
    switch (node.kind) {
        case ForgeAstKind::Number: {
            EnvValue v;
            v.kind = ValueKind::Number;
            v.number = node.number;
            return v;
        }
        case ForgeAstKind::String: {
            EnvValue v;
            v.kind = ValueKind::String;
            v.text = node.text;
            return v;
        }
        case ForgeAstKind::Bool: {
            EnvValue v;
            v.kind = ValueKind::Bool;
            v.boolean = node.boolean;
            return v;
        }
        case ForgeAstKind::Ident: {
            if (std::strcmp(node.text.CStr(), "X") == 0) {
                EnvValue v;
                v.kind = ValueKind::Vec3;
                v.vec3 = Vector3::UnitX;
                return v;
            }
            if (std::strcmp(node.text.CStr(), "Y") == 0) {
                EnvValue v;
                v.kind = ValueKind::Vec3;
                v.vec3 = Vector3::UnitY;
                return v;
            }
            if (std::strcmp(node.text.CStr(), "Z") == 0) {
                EnvValue v;
                v.kind = ValueKind::Vec3;
                v.vec3 = Vector3::UnitZ;
                return v;
            }
            const auto it = env.find(node.text.CStr());
            if (it == env.end()) {
                Error(node, ForgeDiagCode::UndefinedName, "Undefined name");
                return {};
            }
            return it->second;
        }
        case ForgeAstKind::Tuple: {
            EnvValue v;
            if (node.children.GetSize() >= 3) {
                double x = 0, y = 0, z = 0;
                if (node.children[0]) {
                    AsNumber(Eval(*node.children[0]), x);
                }
                if (node.children[1]) {
                    AsNumber(Eval(*node.children[1]), y);
                }
                if (node.children[2]) {
                    AsNumber(Eval(*node.children[2]), z);
                }
                v.kind = ValueKind::Vec3;
                v.vec3 = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
                return v;
            }
            if (node.children.GetSize() == 2) {
                // Treat as 2D with z=0 for convenience.
                double x = 0, y = 0;
                if (node.children[0]) {
                    AsNumber(Eval(*node.children[0]), x);
                }
                if (node.children[1]) {
                    AsNumber(Eval(*node.children[1]), y);
                }
                v.kind = ValueKind::Vec3;
                v.vec3 = {static_cast<float>(x), static_cast<float>(y), 0.0F};
                return v;
            }
            return {};
        }
        case ForgeAstKind::List: {
            EnvValue v;
            v.kind = ValueKind::List;
            for (std::size_t i = 0; i < node.children.GetSize(); ++i) {
                if (node.children[i]) {
                    v.list.push_back(Eval(*node.children[i]));
                }
            }
            // Promote 3-number list to vec3 when used as vector literal.
            Vector3 tmp{};
            if (AsVec3(v, tmp)) {
                EnvValue vv;
                vv.kind = ValueKind::Vec3;
                vv.vec3 = tmp;
                return vv;
            }
            return v;
        }
        case ForgeAstKind::Dict: {
            // Returned as List of pairs via a Pose or Clip builder at call site.
            EnvValue v;
            v.kind = ValueKind::List;
            for (std::size_t i = 0; i < node.children.GetSize(); ++i) {
                EnvValue pair;
                pair.kind = ValueKind::List;
                EnvValue key;
                key.kind = ValueKind::String;
                key.text = i < node.keys.GetSize() ? node.keys[i] : Utf8String();
                pair.list.push_back(MoveTemp(key));
                if (node.children[i]) {
                    pair.list.push_back(Eval(*node.children[i]));
                }
                v.list.push_back(MoveTemp(pair));
            }
            return v;
        }
        case ForgeAstKind::Call:
            return EvalCall(node);
        case ForgeAstKind::Pipe:
            return EvalPipe(node);
        default:
            Error(node, ForgeDiagCode::EvalError, "Cannot evaluate node");
            return {};
    }
}

EnvValue EvalContext::EvalCall(const ForgeAstNode& call) {
    const char* name = call.text.CStr();

    auto makeSolid = [&](SharedPtr<ForgeSdfNode> sdf) {
        EnvValue v;
        v.kind = ValueKind::Solid;
        v.solid.sdf = MoveTemp(sdf);
        if (v.solid.sdf) {
            v.solid.mesh = MakeShared<Mesh>(MeshFromAnalyticalSdfLeaf(*v.solid.sdf));
        }
        return v;
    };

    if (std::strcmp(name, "box") == 0) {
        double sx = 1, sy = 1, sz = 1;
        ArgNumber(call, 0, nullptr, sx, 1);
        ArgNumber(call, 1, nullptr, sy, 1);
        ArgNumber(call, 2, nullptr, sz, 1);
        return makeSolid(MakeSdfBox(static_cast<float>(sx), static_cast<float>(sy), static_cast<float>(sz)));
    }
    if (std::strcmp(name, "cyl") == 0) {
        double r = 0.5, h = 1;
        ArgNumber(call, 0, nullptr, r, 0.5);
        ArgNumber(call, 1, nullptr, h, 1);
        return makeSolid(MakeSdfCylinder(static_cast<float>(r), static_cast<float>(h)));
    }
    if (std::strcmp(name, "sphere") == 0) {
        double r = 0.5;
        ArgNumber(call, 0, nullptr, r, 0.5);
        return makeSolid(MakeSdfSphere(static_cast<float>(r)));
    }
    if (std::strcmp(name, "capsule") == 0) {
        double r = 0.25, h = 1;
        ArgNumber(call, 0, nullptr, r, 0.25);
        ArgNumber(call, 1, nullptr, h, 1);
        return makeSolid(MakeSdfCapsule(static_cast<float>(r), static_cast<float>(h)));
    }
    if (std::strcmp(name, "cone") == 0) {
        double r = 0.5, h = 1;
        ArgNumber(call, 0, nullptr, r, 0.5);
        ArgNumber(call, 1, nullptr, h, 1);
        return makeSolid(MakeSdfCone(static_cast<float>(r), static_cast<float>(h)));
    }
    if (std::strcmp(name, "prism") == 0) {
        double n = 6, r = 0.5, h = 1;
        ArgNumber(call, 0, nullptr, n, 6);
        ArgNumber(call, 1, nullptr, r, 0.5);
        ArgNumber(call, 2, nullptr, h, 1);
        return makeSolid(MakeSdfPrism(static_cast<int>(n), static_cast<float>(r), static_cast<float>(h)));
    }
    if (std::strcmp(name, "humanoid") == 0) {
        EnvValue v;
        v.kind = ValueKind::Armature;
        v.armature = MakeHumanoid();
        return v;
    }
    if (std::strcmp(name, "bone") == 0) {
        EnvValue nameV = Arg(call, 0);
        EnvValue parentV = Arg(call, 1);
        double len = 0.2;
        ArgNumber(call, 2, nullptr, len, 0.2);
        ForgeBoneDesc b{};
        b.name = nameV.kind == ValueKind::String ? nameV.text : Utf8String("Bone");
        b.parentName = parentV.kind == ValueKind::String ? parentV.text : Utf8String();
        b.length = static_cast<float>(len);
        EnvValue v;
        v.kind = ValueKind::Armature;
        v.armature.bones.PushBack(MoveTemp(b));
        return v;
    }
    if (std::strcmp(name, "bind") == 0) {
        EnvValue meshV = Arg(call, 0);
        EnvValue armV = Arg(call, 1);
        double radius = 0.35;
        ArgNumber(call, 2, "radius", radius, 0.35);
        if (meshV.kind != ValueKind::Solid || armV.kind != ValueKind::Armature) {
            Error(call, ForgeDiagCode::TypeError, "bind(mesh, armature, ...)");
            return {};
        }
        Mesh mesh = MeshFromSolid(meshV.solid);
        EnvValue v;
        v.kind = ValueKind::Skinned;
        v.skinned = BindDistance(mesh, armV.armature, static_cast<float>(radius));
        v.armature = armV.armature;
        v.solid.coat = meshV.solid.coat;
        return v;
    }
    if (std::strcmp(name, "rigid_skin") == 0) {
        EnvValue meshV = Arg(call, 0);
        if (meshV.kind != ValueKind::Solid) {
            Error(call, ForgeDiagCode::TypeError, "rigid_skin expects solid");
            return {};
        }
        Mesh mesh = MeshFromSolid(meshV.solid);
        auto skinned = MakeShared<SkinnedMesh>(Utf8String("forge_rigid_skin"));
        SkinnedMesh::AppendRigidMeshAsSkinned(mesh, *skinned);
        ForgeArmature arm{};
        ForgeBoneDesc b{};
        b.name = Utf8String("Root");
        arm.bones.PushBack(MoveTemp(b));
        EnvValue v;
        v.kind = ValueKind::Skinned;
        v.skinned = skinned;
        v.armature = MoveTemp(arm);
        v.solid.coat = meshV.solid.coat;
        return v;
    }
    if (std::strcmp(name, "pose") == 0) {
        EnvValue dictV = Arg(call, 1);
        ForgePose pose{};
        if (dictV.kind == ValueKind::List) {
            for (const auto& pair : dictV.list) {
                if (pair.kind != ValueKind::List || pair.list.size() < 2) {
                    continue;
                }
                ForgePoseJoint j{};
                j.boneName = pair.list[0].text;
                AsVec3(pair.list[1], j.eulerDeg);
                pose.joints.PushBack(MoveTemp(j));
            }
        }
        EnvValue v;
        v.kind = ValueKind::Pose;
        v.pose = MoveTemp(pose);
        return v;
    }
    if (std::strcmp(name, "clip") == 0) {
        EnvValue nameV = Arg(call, 0);
        double fps = 30;
        ArgNumber(call, 1, nullptr, fps, 30);
        EnvValue keysV = Arg(call, 2);
        ForgeClip clip{};
        clip.name = nameV.kind == ValueKind::String ? nameV.text : Utf8String("Clip");
        clip.fps = static_cast<float>(fps);
        clip.loop = true;
        if (keysV.kind == ValueKind::List) {
            for (const auto& pair : keysV.list) {
                if (pair.kind != ValueKind::List || pair.list.size() < 2) {
                    continue;
                }
                ForgeClipKey key{};
                key.frame = static_cast<int>(pair.list[0].kind == ValueKind::String
                                                     ? std::atoi(pair.list[0].text.CStr())
                                                     : pair.list[0].number);
                if (pair.list[1].kind == ValueKind::Pose) {
                    key.pose = pair.list[1].pose;
                }
                clip.keys.PushBack(MoveTemp(key));
            }
        }
        EnvValue v;
        v.kind = ValueKind::Clip;
        v.clip = MoveTemp(clip);
        return v;
    }
    if (std::strcmp(name, "export") == 0) {
        EnvValue solidV = Arg(call, 0);
        EnvValue keyV = Arg(call, 1);
        if (solidV.kind != ValueKind::Solid || !scene) {
            Error(call, ForgeDiagCode::ExportError, "export(solid, key)");
            return {};
        }
        scene->rigidMesh = MakeShared<Mesh>(MeshFromSolid(solidV.solid));
        scene->material = solidV.solid.coat;
        scene->exportKind = ForgeExportKind::Rigid;
        scene->exportKey = keyV.kind == ValueKind::String ? keyV.text : Utf8String("forge/rigid");
        return solidV;
    }
    if (std::strcmp(name, "export_skinned") == 0) {
        EnvValue skV = Arg(call, 0);
        EnvValue armV = Arg(call, 1);
        EnvValue clipsV = Arg(call, 2, "clips");
        if (clipsV.kind == ValueKind::Nil) {
            clipsV = Arg(call, 2);
        }
        EnvValue keyV = Arg(call, 3);
        if (keyV.kind == ValueKind::Nil) {
            keyV = Arg(call, 2);
            if (keyV.kind != ValueKind::String) {
                keyV = Arg(call, 3);
            }
        }
        // Support export_skinned(skinned, arm, clips=[...], "key")
        if (skV.kind != ValueKind::Skinned || !scene) {
            Error(call, ForgeDiagCode::ExportError, "export_skinned(skinned, armature, clips, key)");
            return {};
        }
        if (skV.armature.bones.GetSize() > Skeleton::MaxJoints) {
            Error(call, ForgeDiagCode::JointLimit, "Too many joints");
            return {};
        }
        scene->skinnedMesh = skV.skinned;
        scene->armature = armV.kind == ValueKind::Armature ? armV.armature : skV.armature;
        scene->material = skV.solid.coat;
        scene->exportKind = ForgeExportKind::Skinned;
        scene->clips.Clear();
        scene->exportClipNames.Clear();
        if (clipsV.kind == ValueKind::List) {
            for (auto& item : clipsV.list) {
                if (item.kind == ValueKind::Clip) {
                    scene->exportClipNames.PushBack(item.clip.name);
                    scene->clips.PushBack(MoveTemp(item.clip));
                } else if (item.kind == ValueKind::String) {
                    auto it = env.find(item.text.CStr());
                    if (it != env.end() && it->second.kind == ValueKind::Clip) {
                        scene->exportClipNames.PushBack(it->second.clip.name);
                        scene->clips.PushBack(it->second.clip);
                    }
                }
            }
        }
        // Also accept named clips=[idle] where idle is Ident evaluated as list of idents
        scene->exportKey = keyV.kind == ValueKind::String ? keyV.text : Utf8String("forge/skinned");
        if (scene->clips.IsEmpty()) {
            ForgeClip idle{};
            idle.name = Utf8String("Idle");
            idle.fps = 30.0F;
            ForgeClipKey k0{};
            k0.frame = 0;
            ForgeClipKey k1{};
            k1.frame = 30;
            idle.keys.PushBack(MoveTemp(k0));
            idle.keys.PushBack(MoveTemp(k1));
            scene->clips.PushBack(MoveTemp(idle));
        }
        return skV;
    }
    if (std::strcmp(name, "loop_clip") == 0) {
        EnvValue nameV = Arg(call, 0);
        if (nameV.kind == ValueKind::String) {
            auto it = env.find(nameV.text.CStr());
            if (it != env.end() && it->second.kind == ValueKind::Clip) {
                it->second.clip.loop = true;
            }
        }
        return {};
    }

    Error(call, ForgeDiagCode::UnknownVerb, "Unknown call");
    return {};
}

EnvValue EvalContext::EvalPipe(const ForgeAstNode& pipe) {
    if (pipe.children.IsEmpty() || !pipe.children[0]) {
        return {};
    }
    EnvValue lhs = Eval(*pipe.children[0]);
    const char* verb = pipe.text.CStr();

    auto transformSolid = [&](const Matrix4& m) {
        if (lhs.kind != ValueKind::Solid || !lhs.solid.sdf) {
            Error(pipe, ForgeDiagCode::TypeError, "Pipe expects solid");
            return lhs;
        }
        lhs.solid.sdf = MakeSdfTransformed(MoveTemp(lhs.solid.sdf), m);
        if (lhs.solid.mesh) {
            auto transformed = MakeShared<Mesh>(*lhs.solid.mesh);
            TransformMeshInPlace(*transformed, m);
            lhs.solid.mesh = MoveTemp(transformed);
        }
        return lhs;
    };

    if (std::strcmp(verb, "move") == 0) {
        Vector3 t{};
        EnvValue a0 = Arg(pipe, 0);
        if (!AsVec3(a0, t)) {
            double x = 0, y = 0, z = 0;
            ArgNumber(pipe, 0, nullptr, x, 0);
            ArgNumber(pipe, 1, nullptr, y, 0);
            ArgNumber(pipe, 2, nullptr, z, 0);
            t = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
        }
        return transformSolid(Matrix4::Translation(t));
    }
    if (std::strcmp(verb, "turn") == 0) {
        EnvValue axisV = Arg(pipe, 0);
        double deg = 0;
        ArgNumber(pipe, 1, nullptr, deg, 0);
        Vector3 axis = Vector3::UnitY;
        AsVec3(axisV, axis);
        if (axis.LengthSquared() < 1.0e-8F) {
            axis = Vector3::UnitY;
        }
        const Quaternion q = Quaternion::FromAxisAngle(axis.Normalized(), DegreesToRadians(static_cast<float>(deg)));
        return transformSolid(Matrix4::Rotation(q));
    }
    if (std::strcmp(verb, "size") == 0) {
        double sx = 1, sy = 1, sz = 1;
        ArgNumber(pipe, 0, nullptr, sx, 1);
        ArgNumber(pipe, 1, nullptr, sy, sx);
        ArgNumber(pipe, 2, nullptr, sz, sx);
        return transformSolid(Matrix4::Scale(
                {static_cast<float>(sx), static_cast<float>(sy), static_cast<float>(sz)}));
    }
    if (std::strcmp(verb, "fuse") == 0 || std::strcmp(verb, "join") == 0 || std::strcmp(verb, "carve") == 0 ||
        std::strcmp(verb, "keep") == 0) {
        if (lhs.kind != ValueKind::Solid) {
            Error(pipe, ForgeDiagCode::TypeError, "CSG/fuse expects solid");
            return lhs;
        }
        EnvValue other = Arg(pipe, 0);
        EnvValue atList = Arg(pipe, 0, "at");
        if (atList.kind == ValueKind::Nil) {
            atList = Arg(pipe, 1, "at");
        }
        const bool fuseOnly = (std::strcmp(verb, "fuse") == 0) || (std::strcmp(verb, "join") == 0);
        ForgeSdfOp op = ForgeSdfOp::Union;
        if (std::strcmp(verb, "carve") == 0) {
            op = ForgeSdfOp::Difference;
        } else if (std::strcmp(verb, "keep") == 0) {
            op = ForgeSdfOp::Intersection;
        }

        auto applyOne = [&](SolidValue& dst, EnvValue cutter) {
            if (cutter.kind != ValueKind::Solid || !cutter.solid.sdf || !dst.sdf) {
                return;
            }
            if (fuseOnly) {
                SharedPtr<Mesh> a = EnsureSolidMesh(dst);
                SharedPtr<Mesh> b = EnsureSolidMesh(cutter.solid);
                dst.mesh = MakeShared<Mesh>(ConcatMeshes(*a, *b));
                dst.sdf = MakeSdfBinary(ForgeSdfOp::Union, MoveTemp(dst.sdf), MoveTemp(cutter.solid.sdf));
                // Keep analytical fused mesh; do not force SDF extract.
                return;
            }
            dst.sdf = MakeSdfBinary(op, MoveTemp(dst.sdf), MoveTemp(cutter.solid.sdf));
            dst.hasCsg = true;
            dst.mesh = {};  // force SDF extract for boolean results
        };

        if (atList.kind == ValueKind::List && !atList.list.empty()) {
            for (const auto& item : atList.list) {
                Vector3 offset{};
                if (!AsVec3(item, offset)) {
                    continue;
                }
                EnvValue cutter = Arg(pipe, 0);
                if (cutter.kind == ValueKind::Solid && cutter.solid.sdf) {
                    cutter.solid.sdf = MakeSdfTransformed(MoveTemp(cutter.solid.sdf), Matrix4::Translation(offset));
                    if (cutter.solid.mesh) {
                        auto moved = MakeShared<Mesh>(*cutter.solid.mesh);
                        TransformMeshInPlace(*moved, Matrix4::Translation(offset));
                        cutter.solid.mesh = MoveTemp(moved);
                    }
                    applyOne(lhs.solid, MoveTemp(cutter));
                }
            }
        } else {
            applyOne(lhs.solid, MoveTemp(other));
        }
        return lhs;
    }
    if (std::strcmp(verb, "coat") == 0) {
        if (lhs.kind != ValueKind::Solid && lhs.kind != ValueKind::Skinned) {
            Error(pipe, ForgeDiagCode::TypeError, "coat expects solid");
            return lhs;
        }
        EnvValue nameV = Arg(pipe, 0);
        ForgeMaterialCoat coat = lhs.kind == ValueKind::Solid ? lhs.solid.coat : lhs.solid.coat;
        if (nameV.kind == ValueKind::String) {
            coat.name = nameV.text;
        }
        EnvValue colorV = Arg(pipe, 0, "color");
        AsVec3(colorV, coat.color);
        double metal = coat.metallic, rough = coat.roughness;
        ArgNumber(pipe, 0, "metal", metal, coat.metallic);
        ArgNumber(pipe, 0, "metallic", metal, metal);
        ArgNumber(pipe, 0, "rough", rough, coat.roughness);
        ArgNumber(pipe, 0, "roughness", rough, rough);
        coat.metallic = static_cast<float>(metal);
        coat.roughness = static_cast<float>(rough);
        EnvValue emisV = Arg(pipe, 0, "emis");
        AsVec3(emisV, coat.emissive);
        if (lhs.kind == ValueKind::Solid) {
            lhs.solid.coat = MoveTemp(coat);
        } else {
            lhs.solid.coat = MoveTemp(coat);
        }
        return lhs;
    }
    if (std::strcmp(verb, "uv_box") == 0 || std::strcmp(verb, "uv_cyl") == 0 ||
        std::strcmp(verb, "uv_sphere") == 0) {
        if (lhs.kind != ValueKind::Solid && lhs.kind != ValueKind::Skinned) {
            Error(pipe, ForgeDiagCode::TypeError, "uv_* expects solid");
            return lhs;
        }
        ForgeUvMode mode = ForgeUvMode::Box;
        if (std::strcmp(verb, "uv_cyl") == 0) {
            mode = ForgeUvMode::Cyl;
        } else if (std::strcmp(verb, "uv_sphere") == 0) {
            mode = ForgeUvMode::Sphere;
        }
        if (lhs.kind == ValueKind::Solid) {
            lhs.solid.uvMode = mode;
            if (lhs.solid.mesh) {
                ApplyForgeUvProjection(*lhs.solid.mesh, mode);
            }
        } else {
            lhs.solid.uvMode = mode;
        }
        return lhs;
    }
    if (std::strcmp(verb, "paint") == 0) {
        if (lhs.kind != ValueKind::Solid && lhs.kind != ValueKind::Skinned) {
            Error(pipe, ForgeDiagCode::TypeError, "paint expects solid");
            return lhs;
        }
        EnvValue pathV = Arg(pipe, 0);
        if (pathV.kind != ValueKind::String || pathV.text.IsEmpty()) {
            Error(pipe, ForgeDiagCode::TypeError, "paint(\"textures/...\") requires a string path");
            return lhs;
        }
        const ForgeTextureResolver::Result loaded = ForgeTextureResolver::TryLoadAllowlisted(pathV.text.CStr());
        if (!loaded.ok) {
            Error(pipe, ForgeDiagCode::EvalError, loaded.error.IsEmpty() ? "paint() failed" : loaded.error.CStr());
            return lhs;
        }
        if (lhs.kind == ValueKind::Solid) {
            lhs.solid.coat.albedo = loaded.texture;
            lhs.solid.coat.albedoRelPath = loaded.relativePath;
        } else {
            lhs.solid.coat.albedo = loaded.texture;
            lhs.solid.coat.albedoRelPath = loaded.relativePath;
        }
        return lhs;
    }

    Error(pipe, ForgeDiagCode::UnknownVerb, "Unknown pipe verb");
    return lhs;
}

void EvalContext::EvalStmt(const ForgeAstNode& stmt) {
    if (stmt.kind == ForgeAstKind::Binding) {
        if (stmt.children.IsEmpty() || !stmt.children[0]) {
            return;
        }
        env[stmt.text.CStr()] = Eval(*stmt.children[0]);
        return;
    }
    if (stmt.kind == ForgeAstKind::Call) {
        EvalCall(stmt);
        return;
    }
    Error(stmt, ForgeDiagCode::EvalError, "Invalid statement");
}

}  // namespace

bool ForgeEvaluator::Evaluate(
        const ForgeAstNode& program, ForgeScene& outScene, ForgeDiagnosticList& diags) {
    outScene = ForgeScene{};
    if (program.kind != ForgeAstKind::Program) {
        diags.Add(ForgeDiagCode::EvalError, 1, 1, "Expected program");
        return false;
    }
    EvalContext ctx;
    ctx.scene = &outScene;
    ctx.diags = &diags;
    for (std::size_t i = 0; i < program.children.GetSize(); ++i) {
        if (!program.children[i]) {
            continue;
        }
        ctx.EvalStmt(*program.children[i]);
        if (diags.HasError()) {
            return false;
        }
    }
    if (outScene.exportKind == ForgeExportKind::None) {
        diags.Add(ForgeDiagCode::ExportError, 1, 1, "Missing export(...) or export_skinned(...)");
        return false;
    }
    return true;
}

}  // namespace Afire
