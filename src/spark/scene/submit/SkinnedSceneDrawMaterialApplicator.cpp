#include "spark/scene/submit/SkinnedSceneDrawMaterialApplicator.hpp"

#include "spark/scene/submit/SceneSkinnedDrawPalette.hpp"

#include "spark/ecs/components/rendering/MaterialComponent.hpp"
#include "spark/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "spark/scene/mesh/MeshSubmesh.hpp"
#include "spark/scene/mesh/SkinnedMesh.hpp"
#include "spark/scene/submit/SceneSubmit.hpp"
#include "spark/scene/submit/SceneTextureLayerOverflow.hpp"

namespace Spark {

SkinnedSceneDrawMaterialApplicator::TextureLayerResolver::TextureLayerResolver(
        const SceneSubmitDetail::FindSceneTextureFn& inFindTexture)
        : findTexture(inFindTexture) {}

std::int32_t SkinnedSceneDrawMaterialApplicator::TextureLayerResolver::Resolve(
        const SharedPtr<Texture2D>& texture,
        Vector2* uvScale,
        Vector2* uvOffset) const {
    return findTexture(texture, uvScale, uvOffset);
}

SkinnedSceneDrawMaterialApplicator::SkinnedSceneDrawMaterialApplicator(
        SceneRenderParams& inRenderParams,
        const SceneSubmitDetail::FindSceneTextureFn& findTexture)
        : renderParams(inRenderParams), textureResolver(findTexture) {}

void SkinnedSceneDrawMaterialApplicator::ApplyMaterial(SceneDrawItem& item, const MaterialComponent& material) {
    renderParams.textureLayerResolveMaterialPath.Clear();
    ApplyMaterialComponentToSceneDrawItem(item, &material, &renderParams);
    item.textureLayer = -1;
    item.normalMapLayer = -1;
    item.metallicRoughnessMapLayer = -1;
    item.emissiveMapLayer = -1;
    item.iridescenceThicknessMapLayer = -1;
    item.sheenColorMapLayer = -1;
    item.sheenRoughnessMapLayer = -1;
    renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Albedo;
    SceneSubmitDetail::ApplyAlbedoTexture(
            item, material.GetBaseColorTexture(), material.GetTint(), textureResolver.GetFindTexture());
    if (material.GetNormalTexture()) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Normal;
        item.normalMapLayer = textureResolver.Resolve(material.GetNormalTexture());
    }
    if (material.GetMetallicRoughnessTexture()) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::MetallicRoughness;
        item.metallicRoughnessMapLayer =
                textureResolver.Resolve(material.GetMetallicRoughnessTexture());
    }
    if (material.GetEmissiveTexture()) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Emissive;
        item.emissiveMapLayer = textureResolver.Resolve(material.GetEmissiveTexture());
    }
    if (material.GetIridescenceThicknessTexture()) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::IridescenceThickness;
        item.iridescenceThicknessMapLayer =
                textureResolver.Resolve(material.GetIridescenceThicknessTexture());
    }
    if (material.GetSheenColorTexture()) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Other;
        item.sheenColorMapLayer = textureResolver.Resolve(material.GetSheenColorTexture());
    }
    if (material.GetSheenRoughnessTexture()) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Other;
        item.sheenRoughnessMapLayer = textureResolver.Resolve(material.GetSheenRoughnessTexture());
    }
}

void SkinnedSceneDrawMaterialApplicator::ApplySlot(
        SceneDrawItem& item,
        const MultiMaterialComponent::Slot& slot) {
    renderParams.textureLayerResolveMaterialPath = slot.materialAssetKey;
    ApplyMultiMaterialSlotToSceneDrawItem(item, slot, &renderParams);
    item.textureLayer = -1;
    item.normalMapLayer = -1;
    item.metallicRoughnessMapLayer = -1;
    item.emissiveMapLayer = -1;
    item.iridescenceThicknessMapLayer = -1;
    item.sheenColorMapLayer = -1;
    item.sheenRoughnessMapLayer = -1;
    renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Albedo;
    SceneSubmitDetail::ApplyAlbedoTexture(item, slot.baseColor, slot.tint, textureResolver.GetFindTexture());
    if (slot.normalMap) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Normal;
        item.normalMapLayer = textureResolver.Resolve(slot.normalMap);
    }
    if (slot.metallicRoughness) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::MetallicRoughness;
        item.metallicRoughnessMapLayer = textureResolver.Resolve(slot.metallicRoughness);
    }
    if (slot.emissiveMap) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Emissive;
        item.emissiveMapLayer = textureResolver.Resolve(slot.emissiveMap);
    }
    if (slot.iridescenceThicknessMap) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::IridescenceThickness;
        item.iridescenceThicknessMapLayer = textureResolver.Resolve(slot.iridescenceThicknessMap);
    }
    if (slot.sheenColorMap) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Other;
        item.sheenColorMapLayer = textureResolver.Resolve(slot.sheenColorMap);
    }
    if (slot.sheenRoughnessMap) {
        renderParams.textureLayerResolveMapKind = SceneTextureMapKind::Other;
        item.sheenRoughnessMapLayer = textureResolver.Resolve(slot.sheenRoughnessMap);
    }
}

void SkinnedSceneDrawMaterialApplicator::AppendSkinnedDraws(
        Array<SceneDrawItem>& drawList,
        SceneDrawItem baseItem,
        const SkinnedMesh& mesh,
        const MaterialComponent* material,
        const MultiMaterialComponent* multiMaterial) {
    const Array<MeshSubmesh>& submeshes = mesh.GetSubmeshes();
    if (submeshes.IsEmpty() || multiMaterial == nullptr) {
        SceneSkinnedDrawPalette::AssignSubmitHandle(renderParams, baseItem);
        SceneDrawItem item = baseItem;
        item.submeshIndex = kSceneDrawFullSubmesh;
        if (material != nullptr) {
            ApplyMaterial(item, *material);
        } else if (multiMaterial != nullptr && multiMaterial->GetSlotCount() > 0U) {
            ApplySlot(item, multiMaterial->GetSlot(0U));
        }
        drawList.PushBack(item);
        return;
    }

    SceneSkinnedDrawPalette::AssignSubmitHandle(renderParams, baseItem);
    for (std::size_t submeshIndex = 0; submeshIndex < submeshes.GetSize(); ++submeshIndex) {
        SceneDrawItem item = baseItem;
        item.jointPaletteShared = baseItem.jointPaletteShared;
        item.skinnedPaletteHandle = baseItem.skinnedPaletteHandle;
        SceneSkinnedDrawPalette::MirrorSharedIntoLocal(item);
        item.submeshIndex = static_cast<std::uint32_t>(submeshIndex);
        const MeshSubmesh& submesh = submeshes[submeshIndex];
        const std::uint32_t materialIndex = submesh.ResolveMaterialIndex(multiMaterial->GetActiveVariantIndex());
        if (materialIndex < multiMaterial->GetSlotCount()) {
            ApplySlot(item, multiMaterial->GetSlot(materialIndex));
        } else if (material != nullptr) {
            ApplyMaterial(item, *material);
        } else if (multiMaterial->GetSlotCount() > 0U) {
            ApplySlot(item, multiMaterial->GetSlot(0U));
        }
        drawList.PushBack(item);
    }
}

}  // namespace Spark
