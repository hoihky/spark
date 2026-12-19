#include "afire/render/shadow/VulkanShadowCastDraw.hpp"

#include "afire/math/Matrix4.hpp"
#include "afire/render/lighting/SceneLightingProfile.hpp"
#include "afire/render/scene/VulkanCustomMeshPool.hpp"
#include "afire/render/scene/VulkanSceneMeshDraw.hpp"
#include "afire/render/scene/VulkanSceneOpaquePass.hpp"
#include "afire/scene/mesh/SceneMeshInstancedBatch.hpp"
#include "afire/scene/submit/SceneMeshInstancedShadowCast.hpp"
#include "afire/render/scene/SceneSkinSsboBatch.hpp"
#include "afire/scene/submit/SceneSkinnedDrawPalette.hpp"

#include <cstring>

namespace Afire {

void RecordShadowCastMeshes(
        const VkCommandBuffer commandBuffer,
        const VkPipeline pipeline,
        const VkPipelineLayout pipelineLayout,
        const VulkanShadowRecordContext& ctx,
        const float lightViewProj[16],
        const std::uint32_t frameIndex) {
    if (!ctx.sceneParamsValid || ctx.scene == nullptr || ctx.vertexBuffer == VK_NULL_HANDLE ||
        ctx.indexBuffer == VK_NULL_HANDLE || pipeline == VK_NULL_HANDLE || pipelineLayout == VK_NULL_HANDLE) {
        return;
    }

    const SceneMeshDrawBindings meshBindings{
            .staticVertexBuffer = ctx.vertexBuffer,
            .staticIndexBuffer = ctx.indexBuffer,
            .customVertexBuffer = ctx.customVertexBuffer,
            .customIndexBuffer = ctx.customIndexBuffer,
            .cubeIndexCount = ctx.cubeIndexCount,
            .planeIndexCount = ctx.planeIndexCount,
            .planeFirstIndex = ctx.planeFirstIndex,
            .cubeVertexOffset = ctx.cubeVertexOffset,
            .planeVertexOffset = ctx.planeVertexOffset,
            .customDrawPacked = ctx.customDrawPacked,
            .customMeshPool = ctx.customMeshPool,
    };

    VulkanShadowPushConstants sh{};
    std::memcpy(sh.lightViewProj, lightViewProj, sizeof(sh.lightViewProj));

    SceneMeshBindState meshBindState{};
    const VkDeviceSize vbOff = 0;

    for (std::size_t di = 0; di < ctx.scene->draws.GetSize(); ++di) {
        const SceneDrawItem& d = ctx.scene->draws[di];
        if (d.skyMode != SceneSkyMode::None) {
            continue;
        }
        if ((d.shadowFlags & kSceneShadowCast) == 0) {
            continue;
        }

        const SceneMeshDrawRange range = ResolveSceneMeshDrawRange(d, di, meshBindings);
        if (!range.drawable) {
            continue;
        }

        BindSceneMeshBuffersForDraw(commandBuffer, range, meshBindings, meshBindState, vbOff);

        sh.useSkinning = 0;
        sh.jointCount = 0;
        sh.skinPaletteBase = 0;
        sh.sp1 = 0;
        if (ctx.skinSsboMapped != nullptr && frameIndex < ctx.skinSsboMapped->GetSize() &&
            (*ctx.skinSsboMapped)[frameIndex] != nullptr && d.skinnedMesh) {
            ApplySkinnedPalettePush(
                    d,
                    ctx.scene,
                    ctx.scene->draws,
                    ctx.skinSsboBatch,
                    ctx.maxSkinJoints,
                    sh.useSkinning,
                    sh.jointCount,
                    sh.skinPaletteBase);
            const bool batched = ctx.skinSsboBatch != nullptr && ctx.skinSsboBatch->uploaded &&
                                   d.skinnedPaletteHandle != SceneRenderParams::kInvalidSkinnedPaletteHandle;
            if (sh.useSkinning != 0 && !batched) {
                const Array<Matrix4>* palette = nullptr;
                if (!d.jointPalette.IsEmpty()) {
                    palette = &d.jointPalette;
                } else {
                    palette = SceneSkinnedDrawPalette::ResolveForDraw(d, ctx.scene, ctx.scene->draws);
                }
                if (palette != nullptr && !palette->IsEmpty()) {
                    const std::uint32_t jc = static_cast<std::uint32_t>(palette->GetSize());
                    if (jc > 0 && jc <= ctx.maxSkinJoints) {
                        auto* jointOut = static_cast<Matrix4*>((*ctx.skinSsboMapped)[frameIndex]);
                        std::memcpy(
                                jointOut + static_cast<std::size_t>(sh.skinPaletteBase),
                                palette->GetData(),
                                static_cast<std::size_t>(jc) * sizeof(Matrix4));
                    }
                }
            }
        }

        std::memcpy(sh.model, d.model.m, sizeof(sh.model));
        vkCmdPushConstants(
                commandBuffer,
                pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT,
                0,
                sizeof(VulkanShadowPushConstants),
                &sh);
        vkCmdDrawIndexed(commandBuffer, range.indexCount, 1, range.firstIndex, range.vertexOffset, 0);
    }
}

void RecordShadowCastInstancedMeshes(
        const VkCommandBuffer commandBuffer,
        const VkPipeline pipeline,
        const VkPipelineLayout pipelineLayout,
        const VulkanShadowRecordContext& ctx,
        const float lightViewProj[16],
        const std::uint32_t frameIndex) {
    if (!ctx.sceneParamsValid || ctx.scene == nullptr || pipeline == VK_NULL_HANDLE ||
        pipelineLayout == VK_NULL_HANDLE || ctx.vertexBuffer == VK_NULL_HANDLE ||
        ctx.indexBuffer == VK_NULL_HANDLE || ctx.opaquePass == nullptr) {
        return;
    }
    if (ctx.scene->meshInstancedBatches.IsEmpty() || ctx.scene->meshInstances.IsEmpty()) {
        return;
    }
    if (!ctx.opaquePass->UploadRigidInstances(frameIndex, *ctx.scene)) {
        return;
    }

    const SceneMeshDrawBindings meshBindings{
            .staticVertexBuffer = ctx.vertexBuffer,
            .staticIndexBuffer = ctx.indexBuffer,
            .customVertexBuffer = ctx.customVertexBuffer,
            .customIndexBuffer = ctx.customIndexBuffer,
            .cubeIndexCount = ctx.cubeIndexCount,
            .planeIndexCount = ctx.planeIndexCount,
            .planeFirstIndex = ctx.planeFirstIndex,
            .cubeVertexOffset = ctx.cubeVertexOffset,
            .planeVertexOffset = ctx.planeVertexOffset,
            .customDrawPacked = ctx.customDrawPacked,
            .customMeshPool = ctx.customMeshPool,
    };

    VulkanShadowPushConstants sh{};
    std::memcpy(sh.lightViewProj, lightViewProj, sizeof(sh.lightViewProj));
    std::memcpy(sh.model, Matrix4::Identity.m, sizeof(sh.model));
    sh.useSkinning = 0;
    sh.jointCount = 0;
    sh.sp1 = 0;

    SceneMeshBindState meshBindState{};
    const VkDeviceSize vbOffset = 0;

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);

    for (std::size_t bi = 0; bi < ctx.scene->meshInstancedBatches.GetSize(); ++bi) {
        const SceneMeshInstancedBatch& batch = ctx.scene->meshInstancedBatches[bi];
        if (!SceneMeshInstancedBatchCastsDirectionalShadow(batch)) {
            continue;
        }

        const SceneDrawItem& d = batch.GetDrawTemplate();
        SceneMeshDrawRange range{};
        if (d.mesh == SceneMeshSlot::UnitCube || d.mesh == SceneMeshSlot::GroundPlane) {
            range = ResolveSceneMeshDrawRange(d, 0, meshBindings);
        } else if (d.mesh == SceneMeshSlot::Custom && d.customMesh && ctx.customMeshPool != nullptr) {
            const CustomMeshGpuSlice slice = ctx.customMeshPool->TryGetRigidMeshSlice(d.customMesh.Get());
            if (slice.indexCount > 0U && meshBindings.customVertexBuffer != VK_NULL_HANDLE &&
                meshBindings.customIndexBuffer != VK_NULL_HANDLE) {
                range.drawable = true;
                range.binding = SceneMeshGeometryBinding::CustomDynamic;
                range.indexCount = slice.indexCount;
                range.firstIndex = slice.firstIndex;
                range.vertexOffset = slice.vertexOffset;
            }
        }
        if (!range.drawable || range.indexCount == 0U) {
            continue;
        }

        BindSceneMeshBuffersForDraw(commandBuffer, range, meshBindings, meshBindState, vbOffset);

        sh.skinPaletteBase = static_cast<std::int32_t>(batch.GetInstanceBegin());
        vkCmdPushConstants(
                commandBuffer,
                pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT,
                0,
                sizeof(VulkanShadowPushConstants),
                &sh);
        vkCmdDrawIndexed(
                commandBuffer,
                range.indexCount,
                batch.GetInstanceCount(),
                range.firstIndex,
                range.vertexOffset,
                0);
    }
}

}  // namespace Afire
