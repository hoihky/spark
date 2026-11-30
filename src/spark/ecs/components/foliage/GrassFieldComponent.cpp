#include "spark/ecs/components/foliage/GrassFieldComponent.hpp"

#include "spark/ecs/components/core/TransformComponent.hpp"
#include "spark/ecs/GameObject.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/scene/foliage/GrassBladeMesh.hpp"
#include "spark/scene/foliage/GrassChunkFrustumCull.hpp"
#include "spark/scene/foliage/GrassFieldChunkDistanceSort.hpp"
#include "spark/scene/foliage/GrassFieldInstanceDistanceSort.hpp"
#include "spark/math/Matrix4.hpp"
#include "spark/math/Vector3.hpp"

#include <cstdint>

namespace Spark {

namespace {

constexpr float kChunkDiagonalFactor = 1.42F;

[[nodiscard]] std::uint32_t ResolveInstanceBudget(
        const GrassChunkScatterSettings& settings,
        const std::uint32_t sceneMaxGrassInstancesPerFrame) noexcept {
    const std::uint32_t globalCap = SceneRenderParams::MaxFoliageInstances - 256U;
    std::uint32_t budget = settings.GetMaxVisibleInstances();
    if (sceneMaxGrassInstancesPerFrame > 0U && sceneMaxGrassInstancesPerFrame < budget) {
        budget = sceneMaxGrassInstancesPerFrame;
    }
    return budget < globalCap ? budget : globalCap;
}

[[nodiscard]] float ChunkScatterCullDistanceSq(const GrassChunkScatterSettings& settings) noexcept {
    const float chunkSize = settings.GetChunkSizeMeters();
    const float chunkCullDist = settings.GetMaxViewDistanceMeters() + chunkSize * kChunkDiagonalFactor;
    return chunkCullDist * chunkCullDist;
}

[[nodiscard]] bool IsChunkWithinScatterRange(
        const GrassChunkCoordinate& coord,
        const Vector3& viewPos,
        float chunkSize,
        float cullDistSq) noexcept {
    const float centerDx = coord.WorldCenterX(chunkSize) - viewPos.x;
    const float centerDz = coord.WorldCenterZ(chunkSize) - viewPos.z;
    return centerDx * centerDx + centerDz * centerDz <= cullDistSq;
}

void RebuildMergedInstances(
        const GrassFieldComponent& field,
        const Array<GrassChunkCoordinate>& activeChunkCoords,
        const GrassFieldChunkCache& chunkCache,
        const Vector3& viewPos,
        const Vector3& fieldOriginWorld,
        float chunkSize,
        float scatterCullDistSq,
        float maxViewSq,
        std::uint32_t instanceBudget,
        Array<bool>& pickScratch,
        Array<FoliageInstanceRecord>& mergedInstances) {
    mergedInstances.Clear();
    const float bladeHeight = GrassBladeMesh::DefaultBladeHeight();
    for (std::size_t i = 0; i < activeChunkCoords.GetSize(); ++i) {
        if (mergedInstances.GetSize() >= instanceBudget) {
            break;
        }
        const GrassChunkCoordinate& coord = activeChunkCoords[i];
        if (!field.IsChunkVisibleForStreaming(
                    coord, viewPos, chunkSize, scatterCullDistSq, fieldOriginWorld, bladeHeight)) {
            continue;
        }
        const GrassFieldChunkCache::ChunkPayload* payload = chunkCache.Find(coord);
        if (payload == nullptr) {
            continue;
        }
        const Array<FoliageInstanceRecord>& chunkInstances = payload->GetInstances();
        const std::uint32_t remainingBudget =
                instanceBudget - static_cast<std::uint32_t>(mergedInstances.GetSize());

        if (chunkInstances.GetSize() <= remainingBudget) {
            for (std::size_t j = 0; j < chunkInstances.GetSize(); ++j) {
                if (mergedInstances.GetSize() >= instanceBudget) {
                    break;
                }
                const Matrix4& model = chunkInstances[j].GetModelMatrix();
                const Vector3 worldPos = model.TransformPoint(Vector3::Zero);
                const float dx = worldPos.x - viewPos.x;
                const float dy = worldPos.y - viewPos.y;
                const float dz = worldPos.z - viewPos.z;
                if (dx * dx + dy * dy + dz * dz > maxViewSq) {
                    continue;
                }
                mergedInstances.PushBack(chunkInstances[j]);
            }
        } else {
            GrassFieldInstanceDistanceSort::AppendNearestWithinView(
                    chunkInstances, viewPos, maxViewSq, remainingBudget, mergedInstances, pickScratch);
        }
    }
}

}  // namespace

void GrassFieldComponent::SetStreamingViewWorld(const Vector3& worldPosition) noexcept {
    streamingViewWorld = worldPosition;
    hasStreamingViewWorld = true;
}

void GrassFieldComponent::PrepareForRender(
        GameObject& owner,
        const Vector3& viewWorldPosition,
        const std::uint32_t sceneMaxGrassInstancesPerFrame,
        const Matrix4* viewProjection) {
    SetStreamingViewWorld(viewWorldPosition);
    sceneGrassInstanceBudget = sceneMaxGrassInstancesPerFrame;
    if (viewProjection != nullptr) {
        viewFrustum = Frustum::FromColumnMajorViewProjection(*viewProjection);
        hasViewFrustum = true;
    } else {
        hasViewFrustum = false;
    }
    // Scatter + merge use the same camera / VP as LitScene submit (no mid-frame OnUpdate stream).
    RefreshActiveChunks(owner, viewWorldPosition, StreamingUpdatePass::ScatterAndMerge);
}

void GrassFieldComponent::PrepareForRenderInterop(
        GameObject* owner,
        const Vector3& viewWorldPosition,
        const std::uint32_t sceneMaxGrassInstancesPerFrame) noexcept {
    if (owner == nullptr) {
        return;
    }
    PrepareForRender(*owner, viewWorldPosition, sceneMaxGrassInstancesPerFrame);
}

void GrassFieldComponent::OnUpdate(
        const FrameTiming& timing,
        GameObject& owner,
        IEngineContext& context) {
    (void)timing;
    (void)owner;
    (void)context;
    if (!enabled || terrainProbe.GetTerrainObject() == nullptr) {
        mergedInstances.Clear();
        return;
    }
    if (viewTargetObject == nullptr && !hasStreamingViewWorld) {
        mergedInstances.Clear();
    }
}

Vector3 GrassFieldComponent::ResolveStreamingViewWorld() const noexcept {
    if (hasStreamingViewWorld) {
        return streamingViewWorld;
    }
    if (viewTargetObject == nullptr) {
        return Vector3::Zero;
    }
    const TransformComponent* viewTransform = viewTargetObject->GetComponent<TransformComponent>();
    if (viewTransform == nullptr) {
        return Vector3::Zero;
    }
    return viewTargetObject->GetWorldMatrix().TransformPoint(viewTransform->GetLocalTransform().translation);
}

bool GrassFieldComponent::IsChunkVisibleForStreaming(
        const GrassChunkCoordinate& coord,
        const Vector3& viewPos,
        const float chunkSize,
        const float scatterCullDistSq,
        const Vector3& fieldOriginWorld,
        const float bladeHeightMeters) const noexcept {
    if (!IsChunkWithinScatterRange(coord, viewPos, chunkSize, scatterCullDistSq)) {
        return false;
    }
    if (!hasViewFrustum) {
        return true;
    }
    return GrassChunkFrustumCull::IntersectsChunk(
            coord, chunkSize, viewFrustum, terrainProbe, bladeHeightMeters, fieldOriginWorld);
}

bool GrassFieldComponent::ScatterChunksInViewRange(GameObject& owner, const Vector3& viewPos) {
    if (activeChunkCoords.IsEmpty()) {
        return false;
    }

    const float chunkSize = scatterSettings.GetChunkSizeMeters();
    const float cullDistSq = ChunkScatterCullDistanceSq(scatterSettings);
    const Vector3 fieldOrigin = owner.GetWorldMatrix().TransformPoint(Vector3::Zero);
    bool scatteredAny = false;

    for (std::size_t i = 0; i < activeChunkCoords.GetSize(); ++i) {
        const GrassChunkCoordinate& coord = activeChunkCoords[i];
        if (!IsChunkWithinScatterRange(coord, viewPos, chunkSize, cullDistSq)) {
            continue;
        }

        GrassFieldChunkCache::ChunkPayload& payload = chunkCache.FindOrInsert(coord);
        if (payload.HasScatterForChunk()) {
            continue;
        }

        payload.EditInstances().Clear();
        scatterBuilder.ScatterChunk(
                coord,
                scatterSettings,
                bounds,
                fieldOrigin,
                terrainProbe,
                payload.EditInstances());
        payload.MarkScatterComplete();
        scatteredAny = true;
    }

    return scatteredAny;
}

void GrassFieldComponent::RefreshActiveChunks(
        GameObject& owner,
        const Vector3& viewPos,
        const StreamingUpdatePass pass) {
    const float chunkSize = scatterSettings.GetChunkSizeMeters();
    const GrassChunkCoordinate center = GrassChunkCoordinate::FromWorldPosition(viewPos.x, viewPos.z, chunkSize);

    if (activeChunkCoords.IsEmpty() || streamingPolicy.NeedsChunkScatterRefresh(center)) {
        neighborhood.BuildAround(center, activeChunkCoords);
        chunkCache.RemoveExcept(activeChunkCoords);
        streamingPolicy.NotifyChunkScatterRefreshed(center);
    }

    (void)ScatterChunksInViewRange(owner, viewPos);

    if (pass == StreamingUpdatePass::ScatterOnly) {
        return;
    }

    GrassFieldChunkDistanceSort::SortByViewDistance(activeChunkCoords, viewPos.x, viewPos.z, chunkSize);

    const std::uint32_t sceneBudget = sceneGrassInstanceBudget > 0U
            ? sceneGrassInstanceBudget
            : SceneRenderParams::DefaultMaxGrassInstancesPerFrame;
    const std::uint32_t instanceBudget = ResolveInstanceBudget(scatterSettings, sceneBudget);
    const float maxViewSq = scatterSettings.GetMaxViewDistanceMeters() *
            scatterSettings.GetMaxViewDistanceMeters();
    const float scatterCullDistSq = ChunkScatterCullDistanceSq(scatterSettings);
    const Vector3 fieldOrigin = owner.GetWorldMatrix().TransformPoint(Vector3::Zero);
    RebuildMergedInstances(
            *this,
            activeChunkCoords,
            chunkCache,
            viewPos,
            fieldOrigin,
            chunkSize,
            scatterCullDistSq,
            maxViewSq,
            instanceBudget,
            mergePickScratch,
            mergedInstances);
}

void GrassFieldComponent::AppendInstanceRecords(Array<FoliageInstanceRecord>& outInstances) const {
    if (!enabled || mergedInstances.IsEmpty()) {
        return;
    }
    for (std::size_t i = 0; i < mergedInstances.GetSize(); ++i) {
        if (outInstances.GetSize() >= SceneRenderParams::MaxFoliageInstances) {
            break;
        }
        outInstances.PushBack(mergedInstances[i]);
    }
}

}  // namespace Spark