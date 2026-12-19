#include <gtest/gtest.h>

#include "afire/animation/Skeleton.hpp"
#include "afire/core/Utility.hpp"
#include "afire/core/Utf8String.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/ecs/components/rendering/MaterialComponent.hpp"
#include "afire/forge/ForgeLang.hpp"
#include "afire/forge/ForgeModelingSubsystem.hpp"
#include "afire/forge/providers/HttpCloudForgeProvider.hpp"
#include "afire/forge/providers/PassthroughForgeProvider.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Transform.hpp"
#include "afire/math/Vector3.hpp"
#include "afire/scene/assets/gltf/GltfAssetBindings.hpp"
#include "afire/scene/core/GameWorld.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

TEST(ForgeParserTest, ParsesBindingAndExport) {
    const char* src =
            "plate = box(1, 2, 3)\n"
            "export(plate, \"props/plate\")\n";
    Afire::ForgeCompileResult r = Afire::ForgeCompile(src);
    ASSERT_TRUE(r.ok) << (r.diagnostics.items.IsEmpty() ? "" : r.diagnostics.items[0].message.CStr());
    EXPECT_EQ(r.scene.exportKind, Afire::ForgeExportKind::Rigid);
    ASSERT_TRUE(static_cast<bool>(r.scene.rigidMesh));
    EXPECT_GT(r.scene.rigidMesh->GetVertices().GetSize(), 0u);
}

TEST(ForgeCsgTest, CarveShrinksSolidVolumeHint) {
    const char* src =
            "a = box(2, 2, 2)\n"
            "b = a | carve(sphere(0.8))\n"
            "export(b, \"props/carved\")\n";
    Afire::ForgeCompileResult carved = Afire::ForgeCompile(src);
    ASSERT_TRUE(carved.ok) << (carved.diagnostics.items.IsEmpty() ? "" : carved.diagnostics.items[0].message.CStr());
    ASSERT_TRUE(static_cast<bool>(carved.scene.rigidMesh));
    EXPECT_GT(carved.scene.rigidMesh->GetIndices().GetSize(), 0u);
    Afire::Vector3 bmin{};
    Afire::Vector3 bmax{};
    ASSERT_TRUE(carved.scene.rigidMesh->TryComputeAxisAlignedBounds(bmin, bmax));
    // Manifold difference should keep the outer box extent (~2).
    EXPECT_NEAR(bmax.x - bmin.x, 2.0F, 0.15F);
    EXPECT_NEAR(bmax.y - bmin.y, 2.0F, 0.15F);
    // Watertight-ish: more than a few quads, not surface-nets debris explosion.
    EXPECT_GT(carved.scene.rigidMesh->GetIndices().GetSize(), 100u);
    EXPECT_LT(carved.scene.rigidMesh->GetIndices().GetSize(), 50000u);
}

TEST(ForgeCsgTest, FlangeMultipleCarvesAtOffsets) {
    const char* src =
            "plate = box(4, 2, 0.4)\n"
            "  | coat(\"steel\", color=(0.55, 0.68, 0.85), metal=0.9, rough=0.25)\n"
            "  | carve(cyl(0.5, 1))\n"
            "  | carve(cyl(0.25, 1), at=[(-1.4,-0.5,0), (-1.4,0.5,0), (1.4,-0.5,0), (1.4,0.5,0)])\n"
            "export(plate, \"props/flange\")\n";
    Afire::ForgeCompileResult r = Afire::ForgeCompile(src);
    ASSERT_TRUE(r.ok) << (r.diagnostics.items.IsEmpty() ? "" : r.diagnostics.items[0].message.CStr());
    ASSERT_TRUE(static_cast<bool>(r.scene.rigidMesh));
    EXPECT_GT(r.scene.rigidMesh->GetIndices().GetSize(), 200u);
    EXPECT_NEAR(r.scene.material.color.x, 0.55F, 1.0e-3F);
}

TEST(ForgeGltfWriterRoundTripTest, RigidGlbLoads) {
    const char* src =
            "p = box(1, 0.2, 1) | coat(\"steel\", color=(0.6,0.7,0.8), metal=0.9, rough=0.2)\n"
            "export(p, \"props/plate\")\n";
    char path[] = "forge_test_rigid.glb";
    Afire::ForgeCompileResult r = Afire::ForgeCompileToGlb(src, path);
    ASSERT_TRUE(r.ok) << (r.diagnostics.items.IsEmpty() ? "" : r.diagnostics.items[0].message.CStr());

    Afire::GameWorld world{};
    auto outcome = world.Assets().TryLoadGltf(path);
    EXPECT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    if (outcome.ok) {
        ASSERT_TRUE(static_cast<bool>(outcome.value.mesh));
        EXPECT_GT(outcome.value.mesh->GetVertices().GetSize(), 0u);
    }
    std::remove(path);
}

TEST(ForgeSkinBindTest, SkinnedExportHasJointsAndWeights) {
    const char* src =
            "body = capsule(0.25, 1.2) | coat(\"skin\", color=(0.9,0.75,0.65), rough=0.6)\n"
            "arm = humanoid()\n"
            "skinned = bind(body, arm, radius=0.45)\n"
            "idle = clip(\"Idle\", 30, {0: pose(arm, {}), 15: pose(arm, {Spine: (0, 8, 0)}), 30: pose(arm, {})})\n"
            "export_skinned(skinned, arm, clips=[idle], \"chars/cap\")\n";
    Afire::ForgeCompileResult r = Afire::ForgeCompile(src);
    ASSERT_TRUE(r.ok) << (r.diagnostics.items.IsEmpty() ? "" : r.diagnostics.items[0].message.CStr());
    ASSERT_EQ(r.scene.exportKind, Afire::ForgeExportKind::Skinned);
    ASSERT_TRUE(static_cast<bool>(r.scene.skinnedMesh));
    // Analytical capsule must be watertight-ish (not SDF surface-nets debris).
    EXPECT_GT(r.scene.skinnedMesh->GetVertices().GetSize(), 100u);
    EXPECT_GT(r.scene.skinnedMesh->GetIndices().GetSize(), 300u);
    EXPECT_GT(r.scene.armature.bones.GetSize(), 1u);
    EXPECT_LE(r.scene.armature.bones.GetSize(), Afire::Skeleton::MaxJoints);
    float wsum = 0.0F;
    const auto& v0 = r.scene.skinnedMesh->GetVertices()[0];
    for (int k = 0; k < 4; ++k) {
        wsum += v0.weights[k];
        EXPECT_LT(v0.joints[k], r.scene.armature.bones.GetSize());
    }
    EXPECT_NEAR(wsum, 1.0F, 1.0e-3F);
}

TEST(ForgeMeshTest, AnalyticalCapsuleIsSmoothNotSdfDebris) {
    const char* src = "p = capsule(0.25, 1.2)\nexport(p, \"props/cap\")\n";
    Afire::ForgeCompileResult r = Afire::ForgeCompile(src);
    ASSERT_TRUE(r.ok) << (r.diagnostics.items.IsEmpty() ? "" : r.diagnostics.items[0].message.CStr());
    ASSERT_TRUE(static_cast<bool>(r.scene.rigidMesh));
    Afire::Vector3 bmin{}, bmax{};
    ASSERT_TRUE(r.scene.rigidMesh->TryComputeAxisAlignedBounds(bmin, bmax));
    EXPECT_NEAR((bmax.y - bmin.y), 1.2F, 0.08F);
    EXPECT_GT(r.scene.rigidMesh->GetIndices().GetSize(), 200u);
}

TEST(ForgeMeshTest, FuseConcatenatesAnalyticalParts) {
    const char* src =
            "a = capsule(0.1, 0.4)\n"
            "b = capsule(0.1, 0.4) | move(0, 0.5, 0)\n"
            "c = a | fuse(b)\n"
            "export(c, \"props/fuse\")\n";
    Afire::ForgeCompileResult r = Afire::ForgeCompile(src);
    ASSERT_TRUE(r.ok) << (r.diagnostics.items.IsEmpty() ? "" : r.diagnostics.items[0].message.CStr());
    ASSERT_TRUE(static_cast<bool>(r.scene.rigidMesh));
    const auto solo = Afire::ForgeCompile("a = capsule(0.1, 0.4)\nexport(a, \"x\")\n");
    ASSERT_TRUE(solo.ok);
    EXPECT_GT(r.scene.rigidMesh->GetVertices().GetSize(), solo.scene.rigidMesh->GetVertices().GetSize());
}

TEST(ForgeClipPlaybackTest, SkinnedGlbRoundTripLoadsSkeletonClips) {
    const char* src =
            "body = capsule(0.25, 1.2) | coat(\"skin\", color=(0.9,0.75,0.65), rough=0.6)\n"
            "arm = humanoid()\n"
            "skinned = bind(body, arm, radius=0.45)\n"
            "idle = clip(\"Idle\", 30, {0: pose(arm, {}), 15: pose(arm, {Spine: (0, 8, 0)}), 30: pose(arm, {})})\n"
            "export_skinned(skinned, arm, clips=[idle], \"chars/cap\")\n";
    char path[] = "forge_test_skinned.glb";
    Afire::ForgeCompileResult r = Afire::ForgeCompileToGlb(src, path);
    ASSERT_TRUE(r.ok) << (r.diagnostics.items.IsEmpty() ? "" : r.diagnostics.items[0].message.CStr());

    Afire::GameWorld world{};
    auto outcome = world.Assets().TryLoadSkinnedGltf(path);
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    ASSERT_TRUE(static_cast<bool>(outcome.value.skeleton));
    EXPECT_GE(outcome.value.skeleton->GetClipCount(), 1u);
    EXPECT_GT(outcome.value.skeleton->GetJointCount(), 1u);
    std::remove(path);
}

TEST(ForgeHumanoidBindTest, ArmVerticesPreferArmJointsNotRoot) {
    // Regression: humanoid Hips @ y=0.9 left arm/leg verts nearest Root, so Idle was invisible.
    const char* src =
            "torso = capsule(0.18, 0.7)\n"
            "head = capsule(0.12, 0.28) | move(0, 0.55, 0)\n"
            "larm = capsule(0.07, 0.55) | turn(Z, 80) | move(-0.38, 0.25, 0)\n"
            "rarm = capsule(0.07, 0.55) | turn(Z, -80) | move(0.38, 0.25, 0)\n"
            "lleg = capsule(0.08, 0.7) | move(-0.12, -0.65, 0)\n"
            "rleg = capsule(0.08, 0.7) | move(0.12, -0.65, 0)\n"
            "body = torso | fuse(head) | fuse(larm) | fuse(rarm) | fuse(lleg) | fuse(rleg)\n"
            "body = body | coat(\"skin\", color=(0.92, 0.62, 0.45), metal=0.0, rough=0.55)\n"
            "arm = humanoid()\n"
            "skinned = bind(body, arm, radius=0.28)\n"
            "idle = clip(\"Idle\", 30, {\n"
            "  0: pose(arm, {}),\n"
            "  15: pose(arm, {LeftUpperArm: (0, 0, 55), RightUpperArm: (0, 0, -55)}),\n"
            "  30: pose(arm, {})\n"
            "})\n"
            "export_skinned(skinned, arm, clips=[idle], \"chars/bind\")\n";
    Afire::ForgeCompileResult compiled = Afire::ForgeCompile(src);
    ASSERT_TRUE(compiled.ok) << (compiled.diagnostics.items.IsEmpty() ? ""
                                                                      : compiled.diagnostics.items[0].message.CStr());
    ASSERT_TRUE(static_cast<bool>(compiled.scene.skinnedMesh));
    std::int32_t leftUpper = -1;
    std::int32_t rightUpper = -1;
    for (std::size_t i = 0; i < compiled.scene.armature.bones.GetSize(); ++i) {
        const char* n = compiled.scene.armature.bones[i].name.CStr();
        if (std::strcmp(n, "LeftUpperArm") == 0) {
            leftUpper = static_cast<std::int32_t>(i);
        }
        if (std::strcmp(n, "RightUpperArm") == 0) {
            rightUpper = static_cast<std::int32_t>(i);
        }
    }
    ASSERT_GE(leftUpper, 0);
    ASSERT_GE(rightUpper, 0);

    std::size_t leftArmVerts = 0;
    std::size_t leftArmWeighted = 0;
    const auto& verts = compiled.scene.skinnedMesh->GetVertices();
    for (std::size_t i = 0; i < verts.GetSize(); ++i) {
        if (verts[i].position.x > -0.25F) {
            continue;
        }
        ++leftArmVerts;
        for (int k = 0; k < 4; ++k) {
            if (static_cast<std::int32_t>(verts[i].joints[k]) == leftUpper && verts[i].weights[k] > 0.2F) {
                ++leftArmWeighted;
                break;
            }
        }
    }
    ASSERT_GT(leftArmVerts, 20u);
    EXPECT_GT(leftArmWeighted * 2u, leftArmVerts) << "majority of left-arm verts should skin to LeftUpperArm";

    char path[] = "forge_test_bind_weights.glb";
    ASSERT_TRUE(Afire::ForgeCompileToGlb(src, path).ok);
    Afire::GameWorld world{};
    auto outcome = world.Assets().TryLoadSkinnedGltf(path);
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    ASSERT_TRUE(static_cast<bool>(outcome.value.skeleton));

    Afire::Array<Afire::Matrix4> bindPal{};
    Afire::Array<Afire::Matrix4> midPal{};
    const std::uint32_t jc = outcome.value.skeleton->GetJointCount();
    bindPal.Resize(jc);
    midPal.Resize(jc);
    outcome.value.skeleton->BuildBindPosePalette(bindPal.GetData(), jc);
    Afire::Array<Afire::Transform> midPose{};
    outcome.value.skeleton->SampleClipPose(0u, 0.5F, midPose);
    outcome.value.skeleton->BuildPaletteFromPose(midPose, midPal.GetData(), jc);

    // Skin a representative left-arm vertex; mid Idle should move it.
    Afire::Vector3 samplePos{-0.5F, 0.25F, 0.0F};
    Afire::Vector3 bindSkinned{};
    Afire::Vector3 midSkinned{};
    const auto& loaded = outcome.value.mesh->GetVertices();
    for (std::size_t i = 0; i < loaded.GetSize(); ++i) {
        if (loaded[i].position.x > -0.35F) {
            continue;
        }
        samplePos = loaded[i].position;
        auto skin = [&](const Afire::Array<Afire::Matrix4>& pal) {
            Afire::Vector3 out{};
            for (int k = 0; k < 4; ++k) {
                const std::uint32_t ji = loaded[i].joints[k];
                const float w = loaded[i].weights[k];
                if (w <= 0.0F || ji >= pal.GetSize()) {
                    continue;
                }
                const Afire::Vector3 p = pal[ji].TransformPoint(samplePos);
                out.x += p.x * w;
                out.y += p.y * w;
                out.z += p.z * w;
            }
            return out;
        };
        bindSkinned = skin(bindPal);
        midSkinned = skin(midPal);
        break;
    }
    const float move = (midSkinned - bindSkinned).Length();
    EXPECT_GT(move, 0.05F) << "Idle should displace left-arm skinned position";
    std::remove(path);
}

TEST(ForgeCoatPipeArgsTest, NamedColorSurvivesCompileAndGlbRoundTrip) {
    // Regression: Pipe LHS used to omit a keys[] slot, so coat(color=...) bound the wrong child
    // and exported white baseColorFactor (looked gray in the showcase).
    const char* src =
            "body = capsule(0.25, 1.2) | coat(\"skin\", color=(0.90, 0.74, 0.62), metal=0.0, rough=0.55)\n"
            "arm = humanoid()\n"
            "skinned = bind(body, arm, radius=0.45)\n"
            "idle = clip(\"Idle\", 30, {\n"
            "  0: pose(arm, {}),\n"
            "  15: pose(arm, {Spine: (0, 22, 0), LeftUpperArm: (0, 0, 45)}),\n"
            "  30: pose(arm, {})\n"
            "})\n"
            "export_skinned(skinned, arm, clips=[idle], \"chars/coat\")\n";
    Afire::ForgeCompileResult compiled = Afire::ForgeCompile(src);
    ASSERT_TRUE(compiled.ok) << (compiled.diagnostics.items.IsEmpty() ? ""
                                                                      : compiled.diagnostics.items[0].message.CStr());
    EXPECT_NEAR(compiled.scene.material.color.x, 0.90F, 1.0e-3F);
    EXPECT_NEAR(compiled.scene.material.color.y, 0.74F, 1.0e-3F);
    EXPECT_NEAR(compiled.scene.material.color.z, 0.62F, 1.0e-3F);
    EXPECT_NEAR(compiled.scene.material.metallic, 0.0F, 1.0e-3F);
    EXPECT_NEAR(compiled.scene.material.roughness, 0.55F, 1.0e-3F);
    ASSERT_FALSE(compiled.scene.clips.IsEmpty());
    EXPECT_GE(compiled.scene.clips[0].keys.GetSize(), 3u);

    char path[] = "forge_test_coat_anim.glb";
    Afire::ForgeCompileResult written = Afire::ForgeCompileToGlb(src, path);
    ASSERT_TRUE(written.ok);

    Afire::GameWorld world{};
    auto outcome = world.Assets().TryLoadSkinnedGltf(path);
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    ASSERT_FALSE(outcome.value.materials.IsEmpty());
    EXPECT_NEAR(outcome.value.materials[0].baseColorFactor.x, 0.90F, 2.0e-2F);
    EXPECT_NEAR(outcome.value.materials[0].baseColorFactor.y, 0.74F, 2.0e-2F);
    EXPECT_NEAR(outcome.value.materials[0].baseColorFactor.z, 0.62F, 2.0e-2F);
    EXPECT_TRUE(outcome.value.materials[0].HasPresentationContent());

    ASSERT_TRUE(static_cast<bool>(outcome.value.skeleton));
    ASSERT_GE(outcome.value.skeleton->GetClipCount(), 1u);
    Afire::Array<Afire::Transform> rest{};
    Afire::Array<Afire::Transform> mid{};
    outcome.value.skeleton->SampleClipPose(0u, 0.0F, rest);
    outcome.value.skeleton->SampleClipPose(0u, 0.5F, mid);
    ASSERT_EQ(rest.GetSize(), mid.GetSize());
    bool poseDiffers = false;
    for (std::size_t i = 0; i < rest.GetSize(); ++i) {
        const float dq = std::fabs(rest[i].rotation.x - mid[i].rotation.x) +
                         std::fabs(rest[i].rotation.y - mid[i].rotation.y) +
                         std::fabs(rest[i].rotation.z - mid[i].rotation.z) +
                         std::fabs(rest[i].rotation.w - mid[i].rotation.w);
        if (dq > 1.0e-3F) {
            poseDiffers = true;
            break;
        }
    }
    EXPECT_TRUE(poseDiffers) << "Idle mid-frame pose should differ from rest";

    Afire::GameObject* go = world.CreateGameObject();
    ASSERT_NE(go, nullptr);
    Afire::GltfAssetBinder::BindSkinnedMesh(*go, outcome.value);
    const auto* mat = go->GetComponent<Afire::MaterialComponent>();
    ASSERT_NE(mat, nullptr);
    EXPECT_NEAR(mat->GetTint().x, 0.90F, 2.0e-2F);
    EXPECT_NEAR(mat->GetTint().y, 0.74F, 2.0e-2F);
    EXPECT_NEAR(mat->GetTint().z, 0.62F, 2.0e-2F);
    std::remove(path);
}

TEST(ForgePaintTest, AllowlistedAlbedoEmbedsInGlb) {
    const char* src =
            "p = box(1, 0.2, 1)\n"
            "  | uv_box()\n"
            "  | coat(\"wood\", color=(1,1,1), metal=0.0, rough=0.7)\n"
            "  | paint(\"textures/forest_texture.png\")\n"
            "export(p, \"props/painted\")\n";
    Afire::ForgeCompileResult compiled = Afire::ForgeCompile(src);
    ASSERT_TRUE(compiled.ok) << (compiled.diagnostics.items.IsEmpty() ? ""
                                                                      : compiled.diagnostics.items[0].message.CStr());
    ASSERT_TRUE(static_cast<bool>(compiled.scene.material.albedo));
    EXPECT_GT(compiled.scene.material.albedo->GetWidth(), 0u);

    char path[] = "forge_test_paint.glb";
    ASSERT_TRUE(Afire::ForgeCompileToGlb(src, path).ok);

    Afire::GameWorld world{};
    auto outcome = world.Assets().TryLoadGltf(path);
    ASSERT_TRUE(outcome.ok) << outcome.errorMessage.CStr();
    ASSERT_FALSE(outcome.value.materials.IsEmpty());
    EXPECT_TRUE(static_cast<bool>(outcome.value.materials[0].baseColor));
    EXPECT_TRUE(outcome.value.materials[0].HasPresentationContent());
    std::remove(path);
}

TEST(ForgePaintTest, RejectsPathOutsideAllowlist) {
    const char* src =
            "p = box(1,1,1) | paint(\"/tmp/not_an_asset.png\")\n"
            "export(p, \"props/bad\")\n";
    Afire::ForgeCompileResult compiled = Afire::ForgeCompile(src);
    EXPECT_FALSE(compiled.ok);
    EXPECT_FALSE(compiled.diagnostics.items.IsEmpty());
}

TEST(ForgeProviderPassthroughTest, ScriptUnchanged) {
    Afire::PassthroughForgeProvider provider{};
    Afire::ForgePrompt prompt{};
    prompt.text = Afire::Utf8String("p = box(1,1,1)\nexport(p, \"x\")\n");
    Afire::ForgePromptResult out = provider.Request(prompt);
    ASSERT_TRUE(out.ok);
    EXPECT_STREQ(out.forgeScript.CStr(), prompt.text.CStr());
}

TEST(ForgeProviderHttpCloudTest, EmitsSkinnedTemplate) {
    Afire::HttpCloudForgeProvider provider{};
    Afire::ForgePrompt prompt{};
    prompt.text = Afire::Utf8String("make a character");
    Afire::ForgePromptResult out = provider.Request(prompt);
    ASSERT_TRUE(out.ok);
    Afire::ForgeCompileResult compiled = Afire::ForgeCompile(out.forgeScript.CStr());
    ASSERT_TRUE(compiled.ok) << (compiled.diagnostics.items.IsEmpty() ? "" : compiled.diagnostics.items[0].message.CStr());
    EXPECT_EQ(compiled.scene.exportKind, Afire::ForgeExportKind::Skinned);
}

TEST(ForgeSubsystemTest, BuildFromScriptRegistersAsset) {
    Afire::GameWorld world{};
    Afire::ForgeModelingSubsystem forge{};
    char path[] = "forge_subsystem_test.glb";
    Afire::ForgeBuildRequest req{};
    req.script = Afire::Utf8String("p = box(0.5,0.5,0.5)\nexport(p, \"forge/box\")\n");
    req.cacheKey = Afire::Utf8String("forge/box");
    req.outputGlbPath = Afire::Utf8String(path);
    req.flags = Afire::ForgeBuildFlags::None;
    forge.RequestBuild(Afire::MoveTemp(req));
    forge.Pump(world);
    ASSERT_EQ(forge.GetCompletedResults().GetSize(), 1u);
    EXPECT_TRUE(forge.GetCompletedResults()[0].ok)
            << (forge.GetCompletedResults()[0].diagnostics.items.IsEmpty()
                        ? ""
                        : forge.GetCompletedResults()[0].diagnostics.items[0].message.CStr());
    std::remove(path);
}
