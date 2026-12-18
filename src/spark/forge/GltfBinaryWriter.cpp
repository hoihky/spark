#include "spark/forge/GltfBinaryWriter.hpp"

#include "spark/math/Constants.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/math/Quaternion.hpp"
#include "spark/math/Vector3.hpp"
#include "spark/scene/mesh/Mesh.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"
#include "spark/scene/texture/Texture2D.hpp"

#include "stb_image_write.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace Spark {
namespace {

void AppendBytes(std::vector<std::uint8_t>& bin, const void* data, const std::size_t size) {
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    bin.insert(bin.end(), bytes, bytes + size);
}

void Pad4(std::vector<std::uint8_t>& data, const std::uint8_t padByte = 0x20) {
    while ((data.size() % 4) != 0) {
        data.push_back(padByte);
    }
}

[[nodiscard]] std::string JsonEscape(const char* s) {
    std::string out;
    if (s == nullptr) {
        return out;
    }
    for (const char* p = s; *p != '\0'; ++p) {
        if (*p == '"' || *p == '\\') {
            out.push_back('\\');
        }
        out.push_back(*p);
    }
    return out;
}

struct AccessorInfo {
    int bufferView = 0;
    int byteOffset = 0;
    int count = 0;
    std::string type;
    int componentType = 5126;  // FLOAT
    bool normalized = false;
    Vector3 minP{};
    Vector3 maxP{};
    bool hasMinMax = false;
};

}  // namespace

bool GltfBinaryWriter::Write(const ForgeScene& scene, const char* outPath, ForgeDiagnosticList& diags) {
    if (outPath == nullptr || outPath[0] == '\0') {
        diags.Add(ForgeDiagCode::IoError, 1, 1, "Invalid output path");
        return false;
    }

    const bool skinned = scene.exportKind == ForgeExportKind::Skinned && scene.skinnedMesh;
    const bool rigid = scene.exportKind == ForgeExportKind::Rigid && scene.rigidMesh;
    if (!skinned && !rigid) {
        diags.Add(ForgeDiagCode::ExportError, 1, 1, "Scene has no mesh to export");
        return false;
    }

    std::vector<std::uint8_t> bin;
    std::vector<AccessorInfo> accessors;
    std::vector<int> bufferViewOffsets;
    std::vector<int> bufferViewLengths;
    std::vector<int> bufferViewStrides;
    std::vector<int> bufferViewTargets;

    auto addView = [&](const void* data, int size, int stride, int target) -> int {
        Pad4(bin, 0);
        const int offset = static_cast<int>(bin.size());
        AppendBytes(bin, data, static_cast<std::size_t>(size));
        bufferViewOffsets.push_back(offset);
        bufferViewLengths.push_back(size);
        bufferViewStrides.push_back(stride);
        bufferViewTargets.push_back(target);
        return static_cast<int>(bufferViewOffsets.size() - 1);
    };

    auto addAccessor = [&](AccessorInfo info) -> int {
        accessors.push_back(MoveTemp(info));
        return static_cast<int>(accessors.size() - 1);
    };

    int posAcc = -1;
    int nrmAcc = -1;
    int uvAcc = -1;
    int idxAcc = -1;
    int jointsAcc = -1;
    int weightsAcc = -1;
    int indexCount = 0;
    int vertexCount = 0;

    Vector3 bmin{1e9F, 1e9F, 1e9F};
    Vector3 bmax{-1e9F, -1e9F, -1e9F};

    if (rigid) {
        const Mesh& mesh = *scene.rigidMesh;
        vertexCount = static_cast<int>(mesh.GetVertices().GetSize());
        indexCount = static_cast<int>(mesh.GetIndices().GetSize());
        std::vector<float> positions(static_cast<std::size_t>(vertexCount * 3));
        std::vector<float> normals(static_cast<std::size_t>(vertexCount * 3));
        std::vector<float> uvs(static_cast<std::size_t>(vertexCount * 2));
        for (int i = 0; i < vertexCount; ++i) {
            const auto& v = mesh.GetVertices()[static_cast<std::size_t>(i)];
            positions[static_cast<std::size_t>(i * 3 + 0)] = v.position.x;
            positions[static_cast<std::size_t>(i * 3 + 1)] = v.position.y;
            positions[static_cast<std::size_t>(i * 3 + 2)] = v.position.z;
            normals[static_cast<std::size_t>(i * 3 + 0)] = v.normal.x;
            normals[static_cast<std::size_t>(i * 3 + 1)] = v.normal.y;
            normals[static_cast<std::size_t>(i * 3 + 2)] = v.normal.z;
            uvs[static_cast<std::size_t>(i * 2 + 0)] = v.texCoord.x;
            uvs[static_cast<std::size_t>(i * 2 + 1)] = v.texCoord.y;
            bmin.x = std::min(bmin.x, v.position.x);
            bmin.y = std::min(bmin.y, v.position.y);
            bmin.z = std::min(bmin.z, v.position.z);
            bmax.x = std::max(bmax.x, v.position.x);
            bmax.y = std::max(bmax.y, v.position.y);
            bmax.z = std::max(bmax.z, v.position.z);
        }
        std::vector<std::uint32_t> indices(
                mesh.GetIndices().GetData(), mesh.GetIndices().GetData() + mesh.GetIndices().GetSize());

        const int posView = addView(positions.data(), vertexCount * 12, 12, 34962);
        const int nrmView = addView(normals.data(), vertexCount * 12, 12, 34962);
        const int uvView = addView(uvs.data(), vertexCount * 8, 8, 34962);
        const int idxView = addView(indices.data(), indexCount * 4, 0, 34963);

        AccessorInfo a{};
        a.bufferView = posView;
        a.count = vertexCount;
        a.type = "VEC3";
        a.hasMinMax = true;
        a.minP = bmin;
        a.maxP = bmax;
        posAcc = addAccessor(a);
        a.hasMinMax = false;
        a.bufferView = nrmView;
        nrmAcc = addAccessor(a);
        a.bufferView = uvView;
        a.type = "VEC2";
        uvAcc = addAccessor(a);
        a.bufferView = idxView;
        a.type = "SCALAR";
        a.componentType = 5125;  // UNSIGNED_INT
        a.count = indexCount;
        idxAcc = addAccessor(a);
    } else {
        const SkinnedMesh& mesh = *scene.skinnedMesh;
        vertexCount = static_cast<int>(mesh.GetVertices().GetSize());
        indexCount = static_cast<int>(mesh.GetIndices().GetSize());
        std::vector<float> positions(static_cast<std::size_t>(vertexCount * 3));
        std::vector<float> normals(static_cast<std::size_t>(vertexCount * 3));
        std::vector<float> uvs(static_cast<std::size_t>(vertexCount * 2));
        std::vector<std::uint16_t> joints(static_cast<std::size_t>(vertexCount * 4));
        std::vector<float> weights(static_cast<std::size_t>(vertexCount * 4));
        for (int i = 0; i < vertexCount; ++i) {
            const auto& v = mesh.GetVertices()[static_cast<std::size_t>(i)];
            positions[static_cast<std::size_t>(i * 3 + 0)] = v.position.x;
            positions[static_cast<std::size_t>(i * 3 + 1)] = v.position.y;
            positions[static_cast<std::size_t>(i * 3 + 2)] = v.position.z;
            normals[static_cast<std::size_t>(i * 3 + 0)] = v.normal.x;
            normals[static_cast<std::size_t>(i * 3 + 1)] = v.normal.y;
            normals[static_cast<std::size_t>(i * 3 + 2)] = v.normal.z;
            uvs[static_cast<std::size_t>(i * 2 + 0)] = v.texCoord.x;
            uvs[static_cast<std::size_t>(i * 2 + 1)] = v.texCoord.y;
            for (int k = 0; k < 4; ++k) {
                joints[static_cast<std::size_t>(i * 4 + k)] = static_cast<std::uint16_t>(v.joints[k]);
                weights[static_cast<std::size_t>(i * 4 + k)] = v.weights[k];
            }
            bmin.x = std::min(bmin.x, v.position.x);
            bmin.y = std::min(bmin.y, v.position.y);
            bmin.z = std::min(bmin.z, v.position.z);
            bmax.x = std::max(bmax.x, v.position.x);
            bmax.y = std::max(bmax.y, v.position.y);
            bmax.z = std::max(bmax.z, v.position.z);
        }
        std::vector<std::uint32_t> indices(
                mesh.GetIndices().GetData(), mesh.GetIndices().GetData() + mesh.GetIndices().GetSize());

        const int posView = addView(positions.data(), vertexCount * 12, 12, 34962);
        const int nrmView = addView(normals.data(), vertexCount * 12, 12, 34962);
        const int uvView = addView(uvs.data(), vertexCount * 8, 8, 34962);
        const int jointView = addView(joints.data(), vertexCount * 8, 8, 34962);
        const int weightView = addView(weights.data(), vertexCount * 16, 16, 34962);
        const int idxView = addView(indices.data(), indexCount * 4, 0, 34963);

        AccessorInfo a{};
        a.bufferView = posView;
        a.count = vertexCount;
        a.type = "VEC3";
        a.hasMinMax = true;
        a.minP = bmin;
        a.maxP = bmax;
        posAcc = addAccessor(a);
        a.hasMinMax = false;
        a.bufferView = nrmView;
        nrmAcc = addAccessor(a);
        a.bufferView = uvView;
        a.type = "VEC2";
        uvAcc = addAccessor(a);
        a.bufferView = jointView;
        a.type = "VEC4";
        a.componentType = 5123;  // UNSIGNED_SHORT
        jointsAcc = addAccessor(a);
        a.bufferView = weightView;
        a.componentType = 5126;
        weightsAcc = addAccessor(a);
        a.bufferView = idxView;
        a.type = "SCALAR";
        a.componentType = 5125;
        a.count = indexCount;
        idxAcc = addAccessor(a);
    }

    // Inverse bind + joint local TRS
    int ibmAcc = -1;
    const int jointCount = skinned ? static_cast<int>(scene.armature.bones.GetSize()) : 0;
    std::vector<int> parentOf(static_cast<std::size_t>(std::max(jointCount, 0)), -1);
    std::vector<Vector3> restT(static_cast<std::size_t>(std::max(jointCount, 0)));
    std::vector<Quaternion> restR(static_cast<std::size_t>(std::max(jointCount, 0)), Quaternion::Identity);
    if (skinned && jointCount > 0) {
        for (int i = 0; i < jointCount; ++i) {
            restT[static_cast<std::size_t>(i)] = scene.armature.bones[static_cast<std::size_t>(i)].restTranslation;
            restR[static_cast<std::size_t>(i)] = scene.armature.bones[static_cast<std::size_t>(i)].restRotation;
            parentOf[static_cast<std::size_t>(i)] = -1;
            for (int j = 0; j < jointCount; ++j) {
                if (std::strcmp(
                            scene.armature.bones[static_cast<std::size_t>(j)].name.CStr(),
                            scene.armature.bones[static_cast<std::size_t>(i)].parentName.CStr()) == 0) {
                    parentOf[static_cast<std::size_t>(i)] = j;
                    break;
                }
            }
        }
        std::vector<Matrix4> world(static_cast<std::size_t>(jointCount), Matrix4::Identity);
        for (int pass = 0; pass < jointCount; ++pass) {
            for (int i = 0; i < jointCount; ++i) {
                const Matrix4 local = Matrix4::Translation(restT[static_cast<std::size_t>(i)]) *
                                      Matrix4::Rotation(restR[static_cast<std::size_t>(i)]);
                const int p = parentOf[static_cast<std::size_t>(i)];
                world[static_cast<std::size_t>(i)] =
                        (p >= 0) ? (world[static_cast<std::size_t>(p)] * local) : local;
            }
        }
        std::vector<float> ibm(static_cast<std::size_t>(jointCount * 16));
        for (int i = 0; i < jointCount; ++i) {
            Matrix4 inv{};
            if (!world[static_cast<std::size_t>(i)].TryInvert(inv)) {
                inv = Matrix4::Identity;
            }
            for (int k = 0; k < 16; ++k) {
                ibm[static_cast<std::size_t>(i * 16 + k)] = inv.m[k];
            }
        }
        const int ibmView = addView(ibm.data(), jointCount * 64, 64, 0);
        AccessorInfo a{};
        a.bufferView = ibmView;
        a.count = jointCount;
        a.type = "MAT4";
        ibmAcc = addAccessor(a);
    }

    // Animation samplers
    struct AnimChannelRef {
        int sampler = 0;
        int node = 0;
        const char* path = "rotation";
    };
    std::vector<AnimChannelRef> animChannels;
    std::vector<int> animSamplerInput;
    std::vector<int> animSamplerOutput;

    if (skinned) {
        for (std::size_t ci = 0; ci < scene.clips.GetSize(); ++ci) {
            const ForgeClip& clip = scene.clips[ci];
            const float fps = std::max(1.0F, clip.fps);
            // Collect union of bones animated
            for (std::size_t bi = 0; bi < scene.armature.bones.GetSize(); ++bi) {
                const Utf8String& boneName = scene.armature.bones[bi].name;
                bool used = false;
                for (std::size_t k = 0; k < clip.keys.GetSize(); ++k) {
                    for (std::size_t j = 0; j < clip.keys[k].pose.joints.GetSize(); ++j) {
                        if (std::strcmp(clip.keys[k].pose.joints[j].boneName.CStr(), boneName.CStr()) == 0) {
                            used = true;
                            break;
                        }
                    }
                }
                // Always emit at least Root/Spine channel if keys empty — use rest for all bones with 2 keys
                if (!used && clip.keys.GetSize() >= 2 &&
                    (std::strcmp(boneName.CStr(), "Spine") == 0 || std::strcmp(boneName.CStr(), "Root") == 0)) {
                    used = true;
                }
                if (!used && clip.keys.IsEmpty()) {
                    used = (bi == 0);
                }
                if (!used) {
                    continue;
                }

                std::vector<float> times;
                std::vector<float> quats;
                if (clip.keys.IsEmpty()) {
                    times = {0.0F, 1.0F};
                    const Quaternion q = restR[bi];
                    for (int t = 0; t < 2; ++t) {
                        quats.push_back(q.x);
                        quats.push_back(q.y);
                        quats.push_back(q.z);
                        quats.push_back(q.w);
                    }
                } else {
                    for (std::size_t k = 0; k < clip.keys.GetSize(); ++k) {
                        times.push_back(static_cast<float>(clip.keys[k].frame) / fps);
                        Quaternion q = restR[bi];
                        for (std::size_t j = 0; j < clip.keys[k].pose.joints.GetSize(); ++j) {
                            const auto& pj = clip.keys[k].pose.joints[j];
                            if (std::strcmp(pj.boneName.CStr(), boneName.CStr()) != 0) {
                                continue;
                            }
                            const Quaternion rx = Quaternion::FromAxisAngle(
                                    Vector3::UnitX, DegreesToRadians(pj.eulerDeg.x));
                            const Quaternion ry = Quaternion::FromAxisAngle(
                                    Vector3::UnitY, DegreesToRadians(pj.eulerDeg.y));
                            const Quaternion rz = Quaternion::FromAxisAngle(
                                    Vector3::UnitZ, DegreesToRadians(pj.eulerDeg.z));
                            q = (rz * (ry * rx) * restR[bi]).Normalized();
                        }
                        quats.push_back(q.x);
                        quats.push_back(q.y);
                        quats.push_back(q.z);
                        quats.push_back(q.w);
                    }
                }
                const int timeView = addView(times.data(), static_cast<int>(times.size() * 4), 4, 0);
                const int quatView = addView(quats.data(), static_cast<int>(quats.size() * 4), 16, 0);
                AccessorInfo tin{};
                tin.bufferView = timeView;
                tin.count = static_cast<int>(times.size());
                tin.type = "SCALAR";
                const int tinAcc = addAccessor(tin);
                AccessorInfo qacc{};
                qacc.bufferView = quatView;
                qacc.count = static_cast<int>(times.size());
                qacc.type = "VEC4";
                const int qAcc = addAccessor(qacc);
                animSamplerInput.push_back(tinAcc);
                animSamplerOutput.push_back(qAcc);
                AnimChannelRef ch{};
                ch.sampler = static_cast<int>(animSamplerInput.size() - 1);
                ch.node = bi;  // joint node index offset applied later
                ch.path = "rotation";
                animChannels.push_back(ch);
            }
        }
    }

    // Optional embedded albedo for paint().
    int albedoImageView = -1;
    if (scene.material.albedo) {
        const Texture2D& tex = *scene.material.albedo;
        const std::uint32_t tw = tex.GetWidth();
        const std::uint32_t th = tex.GetHeight();
        const Array<std::uint8_t>& rgba = tex.GetRgba();
        if (tw > 0 && th > 0 && rgba.GetSize() >= static_cast<std::size_t>(tw) * static_cast<std::size_t>(th) * 4U) {
            std::vector<std::uint8_t> pngBytes;
            auto pngWrite = [](void* context, void* data, int size) {
                auto* out = static_cast<std::vector<std::uint8_t>*>(context);
                const auto* bytes = static_cast<const std::uint8_t*>(data);
                out->insert(out->end(), bytes, bytes + size);
            };
            if (stbi_write_png_to_func(
                        pngWrite,
                        &pngBytes,
                        static_cast<int>(tw),
                        static_cast<int>(th),
                        4,
                        rgba.GetData(),
                        static_cast<int>(tw * 4)) != 0 &&
                !pngBytes.empty()) {
                albedoImageView = addView(pngBytes.data(), static_cast<int>(pngBytes.size()), 0, 0);
            }
        }
    }

    // Build JSON
    std::string json;
    json += "{\"asset\":{\"version\":\"2.0\",\"generator\":\"SparkForge\"},";
    json += "\"buffers\":[{\"byteLength\":";
    json += std::to_string(bin.size());
    json += "}],\"bufferViews\":[";
    for (std::size_t i = 0; i < bufferViewOffsets.size(); ++i) {
        if (i) {
            json += ",";
        }
        json += "{\"buffer\":0,\"byteOffset\":" + std::to_string(bufferViewOffsets[i]);
        json += ",\"byteLength\":" + std::to_string(bufferViewLengths[i]);
        if (bufferViewStrides[i] > 0) {
            json += ",\"byteStride\":" + std::to_string(bufferViewStrides[i]);
        }
        if (bufferViewTargets[i] > 0) {
            json += ",\"target\":" + std::to_string(bufferViewTargets[i]);
        }
        json += "}";
    }
    json += "],\"accessors\":[";
    for (std::size_t i = 0; i < accessors.size(); ++i) {
        if (i) {
            json += ",";
        }
        const auto& a = accessors[i];
        json += "{\"bufferView\":" + std::to_string(a.bufferView);
        json += ",\"byteOffset\":" + std::to_string(a.byteOffset);
        json += ",\"componentType\":" + std::to_string(a.componentType);
        json += ",\"count\":" + std::to_string(a.count);
        json += ",\"type\":\"" + a.type + "\"";
        if (a.hasMinMax) {
            char buf[128];
            std::snprintf(
                    buf,
                    sizeof(buf),
                    ",\"min\":[%.6f,%.6f,%.6f],\"max\":[%.6f,%.6f,%.6f]",
                    a.minP.x,
                    a.minP.y,
                    a.minP.z,
                    a.maxP.x,
                    a.maxP.y,
                    a.maxP.z);
            json += buf;
        }
        json += "}";
    }
    json += "],";

    if (albedoImageView >= 0) {
        json += "\"samplers\":[{\"magFilter\":9729,\"minFilter\":9729,\"wrapS\":10497,\"wrapT\":10497}],";
        json += "\"images\":[{\"mimeType\":\"image/png\",\"bufferView\":" + std::to_string(albedoImageView) + "}],";
        json += "\"textures\":[{\"sampler\":0,\"source\":0}],";
    }

    // Materials (keep escaped name alive for snprintf — JsonEscape returns a temporary).
    const std::string matName =
            scene.material.name.IsEmpty() ? std::string("forge") : JsonEscape(scene.material.name.CStr());
    char matBuf[384];
    if (albedoImageView >= 0) {
        std::snprintf(
                matBuf,
                sizeof(matBuf),
                "\"materials\":[{\"name\":\"%s\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[%.4f,%.4f,%.4f,1],"
                "\"metallicFactor\":%.4f,\"roughnessFactor\":%.4f,\"baseColorTexture\":{\"index\":0}}}]",
                matName.c_str(),
                scene.material.color.x,
                scene.material.color.y,
                scene.material.color.z,
                scene.material.metallic,
                scene.material.roughness);
    } else {
        std::snprintf(
                matBuf,
                sizeof(matBuf),
                "\"materials\":[{\"name\":\"%s\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[%.4f,%.4f,%.4f,1],"
                "\"metallicFactor\":%.4f,\"roughnessFactor\":%.4f}}]",
                matName.c_str(),
                scene.material.color.x,
                scene.material.color.y,
                scene.material.color.z,
                scene.material.metallic,
                scene.material.roughness);
    }
    json += matBuf;
    json += ",";

    // Mesh
    json += "\"meshes\":[{\"primitives\":[{\"attributes\":{";
    json += "\"POSITION\":" + std::to_string(posAcc);
    json += ",\"NORMAL\":" + std::to_string(nrmAcc);
    json += ",\"TEXCOORD_0\":" + std::to_string(uvAcc);
    if (skinned) {
        json += ",\"JOINTS_0\":" + std::to_string(jointsAcc);
        json += ",\"WEIGHTS_0\":" + std::to_string(weightsAcc);
    }
    json += "},\"indices\":" + std::to_string(idxAcc) + ",\"material\":0}]}],";

    // Nodes: joints first (0..jointCount-1), then mesh node
    json += "\"nodes\":[";
    if (skinned) {
        for (int i = 0; i < jointCount; ++i) {
            if (i) {
                json += ",";
            }
            const auto& b = scene.armature.bones[static_cast<std::size_t>(i)];
            json += "{\"name\":\"" + JsonEscape(b.name.CStr()) + "\"";
            char tr[128];
            std::snprintf(
                    tr,
                    sizeof(tr),
                    ",\"translation\":[%.6f,%.6f,%.6f]",
                    restT[static_cast<std::size_t>(i)].x,
                    restT[static_cast<std::size_t>(i)].y,
                    restT[static_cast<std::size_t>(i)].z);
            json += tr;
            char rr[128];
            const Quaternion q = restR[static_cast<std::size_t>(i)];
            std::snprintf(rr, sizeof(rr), ",\"rotation\":[%.6f,%.6f,%.6f,%.6f]", q.x, q.y, q.z, q.w);
            json += rr;
            // children
            bool firstChild = true;
            for (int c = 0; c < jointCount; ++c) {
                if (parentOf[static_cast<std::size_t>(c)] == i) {
                    if (firstChild) {
                        json += ",\"children\":[";
                        firstChild = false;
                    } else {
                        json += ",";
                    }
                    json += std::to_string(c);
                }
            }
            if (!firstChild) {
                json += "]";
            }
            json += "}";
        }
        json += ",{\"name\":\"ForgeMesh\",\"mesh\":0,\"skin\":0}";
    } else {
        json += "{\"name\":\"ForgeMesh\",\"mesh\":0}";
    }
    json += "],";

    if (skinned) {
        json += "\"skins\":[{\"inverseBindMatrices\":" + std::to_string(ibmAcc) + ",\"joints\":[";
        for (int i = 0; i < jointCount; ++i) {
            if (i) {
                json += ",";
            }
            json += std::to_string(i);
        }
        // Find root joints
        json += "],\"skeleton\":0}],";
    }

    if (skinned && !animChannels.empty()) {
        json += "\"animations\":[";
        // One animation combining all channels (matches single Idle export)
        json += "{\"name\":\"";
        json += scene.clips.IsEmpty() ? "Idle" : JsonEscape(scene.clips[0].name.CStr());
        json += "\",\"samplers\":[";
        for (std::size_t i = 0; i < animSamplerInput.size(); ++i) {
            if (i) {
                json += ",";
            }
            json += "{\"input\":" + std::to_string(animSamplerInput[i]) + ",\"output\":" +
                    std::to_string(animSamplerOutput[i]) + ",\"interpolation\":\"LINEAR\"}";
        }
        json += "],\"channels\":[";
        for (std::size_t i = 0; i < animChannels.size(); ++i) {
            if (i) {
                json += ",";
            }
            json += "{\"sampler\":" + std::to_string(animChannels[i].sampler) + ",\"target\":{\"node\":" +
                    std::to_string(animChannels[i].node) + ",\"path\":\"" + animChannels[i].path + "\"}}";
        }
        json += "]}]";
        json += ",";
    }

    // Scene: mesh node must be reachable; include joint roots + mesh
    json += "\"scenes\":[{\"nodes\":[";
    if (skinned) {
        // roots + mesh node
        bool first = true;
        for (int i = 0; i < jointCount; ++i) {
            if (parentOf[static_cast<std::size_t>(i)] < 0) {
                if (!first) {
                    json += ",";
                }
                json += std::to_string(i);
                first = false;
            }
        }
        if (!first) {
            json += ",";
        }
        json += std::to_string(jointCount);  // mesh node index
    } else {
        json += "0";
    }
    json += "]}],\"scene\":0}";

    std::vector<std::uint8_t> jsonBytes(json.begin(), json.end());
    Pad4(jsonBytes, 0x20);
    Pad4(bin, 0x00);

    const std::uint32_t jsonChunkLen = static_cast<std::uint32_t>(jsonBytes.size());
    const std::uint32_t binChunkLen = static_cast<std::uint32_t>(bin.size());
    const std::uint32_t totalLen = 12 + 8 + jsonChunkLen + 8 + binChunkLen;

    FILE* f = std::fopen(outPath, "wb");
    if (f == nullptr) {
        diags.Add(ForgeDiagCode::IoError, 1, 1, "Failed to open output glb");
        return false;
    }
    const std::uint32_t magic = 0x46546C67u;
    const std::uint32_t version = 2;
    std::fwrite(&magic, 4, 1, f);
    std::fwrite(&version, 4, 1, f);
    std::fwrite(&totalLen, 4, 1, f);
    const std::uint32_t jsonType = 0x4E4F534Au;
    std::fwrite(&jsonChunkLen, 4, 1, f);
    std::fwrite(&jsonType, 4, 1, f);
    std::fwrite(jsonBytes.data(), 1, jsonBytes.size(), f);
    const std::uint32_t binType = 0x004E4942u;
    std::fwrite(&binChunkLen, 4, 1, f);
    std::fwrite(&binType, 4, 1, f);
    std::fwrite(bin.data(), 1, bin.size(), f);
    std::fclose(f);
    return true;
}

}  // namespace Spark
