#include "spark/scene/submit/MeshInstancedSceneCollector.hpp"

#include "spark/ecs/components/rendering/MaterialComponent.hpp"
#include "spark/ecs/components/rendering/MeshComponent.hpp"
#include "spark/ecs/components/rendering/MeshLodComponent.hpp"
#include "spark/ecs/components/rendering/RigidMeshInstancedBatchComponent.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/scene/lod/MeshLodSelector.hpp"
#include "spark/scene/lod/MeshLodSubmit.hpp"
#include "spark/scene/mesh/SceneMeshInstancedBatch.hpp"
#include "spark/scene/submit/DrawableSortResolver.hpp"
#include "spark/scene/submit/SceneRigidMeshDrawBuilder.hpp"
#include "spark/scene/submit/SceneSubmit.hpp"
#include "spark/scene/submit/SceneSubmitMaterials.hpp"
#include "spark/scene/submit/detail/SceneSubmitDetail.hpp"
#include "spark/render/lighting/SceneLightingProfile.hpp"

namespace Spark {

namespace {

void ApplyLodResolvedMeshToDrawItem(SceneDrawItem& item, const MeshLodResolvedDraw& resolved) noexcept {
    item.mesh = resolved.meshSlot;
    if (resolved.meshSlot == SceneMeshSlot::Custom) {
        item.customMesh = resolved.rigidMesh;
    } else {
        item.customMesh = SharedPtr<Mesh>{};
    }
    if (item.mesh == SceneMeshSlot::GroundPlane) {
        item.doubleSided = true;
    }
}

SceneDrawItem BuildInstancedDrawTemplate(
        GameObject* object,
        const MeshComponent& meshComponent,
        const MaterialComponent* mat,
        SceneRenderParams& params,
        const SceneSubmitDetail::FindSceneTextureFn& findOrAddTexture,
        const MeshLodResolvedDraw* lodResolved) {
    SceneDrawItem templateItem{};
    templateItem.model = Matrix4::Identity;
    templateItem.albedo = meshComponent.GetAlbedo();
    if (lodResolved != nullptr) {
        ApplyLodResolvedMeshToDrawItem(templateItem, *lodResolved);
    } else {
        templateItem.mesh = meshComponent.GetSlot();
        if (templateItem.mesh == SceneMeshSlot::Custom) {
            templateItem.customMesh = meshComponent.GetMesh();
        }
        if (templateItem.mesh == SceneMeshSlot::GroundPlane) {
            templateItem.doubleSided = true;
        }
    }
    if (mat != nullptr) {
        ApplyMaterialComponentToSceneDrawItem(templateItem, mat, &params);
        SceneRigidMeshDrawBuilder::ApplyAlbedoTexture(
                templateItem, mat->GetBaseColorTexture(), mat->GetTint(), findOrAddTexture);
    }
    templateItem.opacity = 1.0F;
    templateItem.alphaBlend = false;
    const std::int32_t defaultShadowFlags =
            params.shadowsReceiveByDefault ? kSceneShadowCastAndReceive : kSceneShadowCast;
    templateItem.shadowFlags =
            SceneSubmitDetail::ResolveRigidInstancedBatchShadowFlags(mat, defaultShadowFlags);
    DrawableSortResolver::ApplyToSceneDrawItem(*object, templateItem, 0);
    return templateItem;
}

void AppendInstancedBatch(
        SceneRenderParams& params,
        const SceneDrawItem& templateItem,
        const Array<MeshInstanceRecord>& instances) {
    if (instances.IsEmpty()) {
        return;
    }
    if (params.meshInstances.GetSize() + instances.GetSize() > SceneRenderParams::MaxRigidMeshInstances) {
        return;
    }
    const std::uint32_t instanceBegin = static_cast<std::uint32_t>(params.meshInstances.GetSize());
    for (std::size_t i = 0; i < instances.GetSize(); ++i) {
        params.meshInstances.PushBack(instances[i]);
    }
    SceneMeshInstancedBatch batch{};
    batch.SetDrawTemplate(templateItem);
    batch.SetInstanceRange(instanceBegin, static_cast<std::uint32_t>(instances.GetSize()));
    params.meshInstancedBatches.PushBack(batch);
}

void CollectRigidInstancedWithoutLod(
        GameObject* object,
        RigidMeshInstancedBatchComponent& batchComponent,
        const MeshComponent& meshComponent,
        const MaterialComponent* mat,
        SceneRenderParams& params,
        const SceneSubmitDetail::FindSceneTextureFn& findOrAddTexture) {
    const std::uint32_t instanceBegin = static_cast<std::uint32_t>(params.meshInstances.GetSize());
    batchComponent.AppendInstanceRecords(params.meshInstances, object->GetWorldMatrix());
    const std::uint32_t added =
            static_cast<std::uint32_t>(params.meshInstances.GetSize()) - instanceBegin;
    if (added == 0U) {
        return;
    }
    SceneDrawItem templateItem =
            BuildInstancedDrawTemplate(object, meshComponent, mat, params, findOrAddTexture, nullptr);
    SceneMeshInstancedBatch batch{};
    batch.SetDrawTemplate(templateItem);
    batch.SetInstanceRange(instanceBegin, added);
    params.meshInstancedBatches.PushBack(batch);
}

void CollectRigidInstancedWithLod(
        GameObject* object,
        RigidMeshInstancedBatchComponent& batchComponent,
        const MeshComponent& meshComponent,
        const MeshLodComponent& lod,
        const MaterialComponent* mat,
        SceneRenderParams& params,
        const SceneSubmitDetail::FindSceneTextureFn& findOrAddTexture,
        const Vector3& cameraPositionWorld) {
    const std::size_t levelCount = lod.GetLevels().GetSize();
    if (levelCount == 0U) {
        CollectRigidInstancedWithoutLod(
                object, batchComponent, meshComponent, mat, params, findOrAddTexture);
        return;
    }

    Array<Array<MeshInstanceRecord>> buckets{};
    buckets.Resize(levelCount);
    const Matrix4 ownerWorld = object->GetWorldMatrix();
    const bool horizontal = lod.UsesHorizontalDistance();

    batchComponent.ForEachInstanceWorldMatrix(ownerWorld, [&](const Matrix4& instanceWorld) {
        const float distance =
                MeshLodCameraDistanceMeters(cameraPositionWorld, instanceWorld, horizontal);
        const std::uint32_t lodIndex =
                MeshLodSelector::SelectIndexStateless(lod.GetLevels(), distance);
        if (lodIndex >= levelCount) {
            return;
        }
        const MeshLodResolvedDraw resolved =
                MeshLodResolvedRigidForLevelIndex(meshComponent, lod, lodIndex);
        if (resolved.culled) {
            return;
        }
        MeshInstanceRecord record{};
        record.SetModelMatrix(instanceWorld);
        buckets[lodIndex].PushBack(record);
    });

    for (std::size_t lodIndex = 0; lodIndex < levelCount; ++lodIndex) {
        if (buckets[lodIndex].IsEmpty()) {
            continue;
        }
        const MeshLodResolvedDraw resolved =
                MeshLodResolvedRigidForLevelIndex(meshComponent, lod, static_cast<std::uint32_t>(lodIndex));
        if (resolved.culled) {
            continue;
        }
        const SceneDrawItem templateItem = BuildInstancedDrawTemplate(
                object, meshComponent, mat, params, findOrAddTexture, &resolved);
        AppendInstancedBatch(params, templateItem, buckets[lodIndex]);
    }
}

}  // namespace

void MeshInstancedSceneCollector::CollectInto(
        GameWorld& world,
        SceneRenderParams& params,
        const SceneSubmitDetail::FindSceneTextureFn& findOrAddTexture) const {
    params.meshInstancedBatches.Clear();
    params.meshInstances.Clear();

    const Vector3& cameraPositionWorld = params.cameraPositionWorld;

    world.Entities().ForEachActive([&](GameObject* object) {
        if (object == nullptr) {
            return;
        }
        auto* batchComponent = object->GetComponent<RigidMeshInstancedBatchComponent>();
        const MeshComponent* meshComponent = object->GetComponent<MeshComponent>();
        if (batchComponent == nullptr || meshComponent == nullptr || !batchComponent->IsEnabled()) {
            return;
        }
        if (params.meshInstances.GetSize() >= SceneRenderParams::MaxRigidMeshInstances) {
            return;
        }

        const MaterialComponent* mat = object->GetComponent<MaterialComponent>();
        MeshLodComponent* lod = object->GetComponent<MeshLodComponent>();
        if (lod != nullptr && lod->IsEnabled() && !lod->GetLevels().IsEmpty()) {
            CollectRigidInstancedWithLod(
                    object,
                    *batchComponent,
                    *meshComponent,
                    *lod,
                    mat,
                    params,
                    findOrAddTexture,
                    cameraPositionWorld);
        } else {
            CollectRigidInstancedWithoutLod(
                    object, *batchComponent, *meshComponent, mat, params, findOrAddTexture);
        }
    });
}

}  // namespace Spark