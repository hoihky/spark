#pragma once

#include "afire/ecs/components/rendering/MultiMaterialComponent.hpp"
#include "afire/engine/SceneRenderParams.hpp"

namespace Afire {

class MaterialComponent;
struct SceneDrawItem;

/** Copies PBR + toon fields from <c>MaterialComponent</c> into <c>item</c>. */
void ApplyMaterialComponentToSceneDrawItem(
        SceneDrawItem& item,
        const MaterialComponent* mat,
        SceneRenderParams* resolveTextures = nullptr) noexcept;

void ApplyMultiMaterialSlotToSceneDrawItem(
        SceneDrawItem& item,
        const MultiMaterialComponent::Slot& slot,
        SceneRenderParams* resolveTextures = nullptr) noexcept;

}  // namespace Afire