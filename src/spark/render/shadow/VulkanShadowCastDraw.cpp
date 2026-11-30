#include "spark/render/shadow/VulkanShadowCastDraw.hpp"

#include "spark/math/Matrix4.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"
#include "spark/render/scene/VulkanCustomMeshPool.hpp"
#include "spark/render/scene/VulkanSceneMeshDraw.hpp"
#include "spark/render/scene/VulkanSceneOpaquePass.hpp"
#include "spark/scene/mesh/SceneMeshInstancedBatch.hpp"
#include "spark/scene/submit/SceneMeshInstancedShadowCast.hpp"

#include <cstring>

namespace Spark {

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

    enum class ShadowGeom : std::uint8_t { None, StaticScene, CustomDynamic };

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
    };

    VulkanShadowPushConstants sh{};
    std::memcpy(sh.lightViewProj, lightViewProj, sizeof(sh.lightViewProj));

    ShadowGeom bound = ShadowGeom::None;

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

        if (range.binding == SceneMeshGeometryBinding::StaticScene) {
            if (bound != ShadowGeom::StaticScene) {
                const VkDeviceSize vbOff = 0;
                vkCmdBindVertexBuffers(commandBuffer, 0, 1, &ctx.vertexBuffer, &vbOff);
                vkCmdBindIndexBuffer(commandBuffer, ctx.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
                bound = ShadowGeom::StaticScene;
            }
        } else if (range.binding == SceneMeshGeometryBinding::CustomDynamic) {
            if (bound != ShadowGeom::CustomDynamic) {
                const VkDeviceSize vbOff = 0;
                vkCmdBindVertexBuffers(commandBuffer, 0, 1, &ctx.customVertexBuffer, &vbOff);
                vkCmdBindIndexBuffer(commandBuffer, ctx.customIndexBuffer, 0, VK_INDEX_TYPE_UINT32);
                bound = ShadowGeom::CustomDynamic;
            }
        }

        sh.useSkinning = 0;
        sh.jointCount = 0;
        sh.sp0 = 0;
        sh.sp1 = 0;
        if (!d.jointPalette.IsEmpty() && d.skinnedMesh && ctx.skinSsboMapped != nullptr &&
            frameIndex < ctx.skinSsboMapped->GetSize() && (*ctx.skinSsboMapped)[frameIndex] != nullptr) {
            const std::uint32_t jc = static_cast<std::uint32_t>(d.jointPalette.GetSize());
            if (jc > 0 && jc <= ctx.maxSkinJoints) {
                sh.useSkinning = 1;
                sh.jointCount = static_cast<std::int32_t>(jc);
                std::memcpy(
                        (*ctx.skinSsboMapped)[frameIndex],
                        d.jointPalette.GetData(),
                        static_cast<std::size_t>(jc) * sizeof(Matrix4));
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

    enum class ShadowGeom : std::uint8_t { None, StaticScene, CustomDynamic };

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
    };

    VulkanShadowPushConstants sh{};
    std::memcpy(sh.lightViewProj, lightViewProj, sizeof(sh.lightViewProj));
    std::memcpy(sh.model, Matrix4::Identity.m, sizeof(sh.model));
    sh.useSkinning = 0;
    sh.jointCount = 0;
    sh.sp1 = 0;

    ShadowGeom bound = ShadowGeom::None;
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

        if (range.binding == SceneMeshGeometryBinding::StaticScene) {
            if (bound != ShadowGeom::StaticScene) {
                vkCmdBindVertexBuffers(commandBuffer, 0, 1, &ctx.vertexBuffer, &vbOffset);
                vkCmdBindIndexBuffer(commandBuffer, ctx.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
                bound = ShadowGeom::StaticScene;
            }
        } else if (range.binding == SceneMeshGeometryBinding::CustomDynamic) {
            if (bound != ShadowGeom::CustomDynamic) {
                vkCmdBindVertexBuffers(commandBuffer, 0, 1, &ctx.customVertexBuffer, &vbOffset);
                vkCmdBindIndexBuffer(commandBuffer, ctx.customIndexBuffer, 0, VK_INDEX_TYPE_UINT32);
                bound = ShadowGeom::CustomDynamic;
            }
        }

        sh.sp0 = static_cast<std::int32_t>(batch.GetInstanceBegin());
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

}  // namespace Spark
