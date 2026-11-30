#include "spark/scene/submit/SceneSkinnedDrawPalette.hpp"

#include <cmath>

namespace Spark {

namespace {

[[nodiscard]] const Array<Matrix4>* BestPaletteForInstance(
        const SceneDrawItem& anchor,
        const Array<SceneDrawItem*>& items) noexcept {
    const Array<Matrix4>* bestPalette = nullptr;
    std::size_t bestJointCount = 0;
    for (std::size_t i = 0; i < items.GetSize(); ++i) {
        const SceneDrawItem* item = items[i];
        if (item == nullptr || !SceneSkinnedDrawPalette::SameSkinnedDrawInstance(anchor, *item)) {
            continue;
        }
        const Array<Matrix4>* candidate = nullptr;
        if (item->jointPaletteShared && !item->jointPaletteShared->IsEmpty()) {
            candidate = item->jointPaletteShared.Get();
        } else if (!item->jointPalette.IsEmpty()) {
            candidate = &item->jointPalette;
        }
        if (candidate == nullptr) {
            continue;
        }
        const std::size_t jc = candidate->GetSize();
        if (jc > bestJointCount) {
            bestJointCount = jc;
            bestPalette = candidate;
        }
    }
    return bestPalette;
}

void CollectSkinnedDrawPointers(SceneRenderParams& params, Array<SceneDrawItem*>& out) noexcept {
    out.Clear();
    for (std::size_t i = 0; i < params.draws.GetSize(); ++i) {
        out.PushBack(&params.draws[i]);
    }
    for (std::size_t i = 0; i < params.transparentDraws.GetSize(); ++i) {
        out.PushBack(&params.transparentDraws[i]);
    }
    for (std::size_t i = 0; i < params.waterDraws.GetSize(); ++i) {
        out.PushBack(&params.waterDraws[i].item);
    }
}

void UnifySharedPalettesPerInstance(Array<SceneDrawItem*>& items) noexcept {
    const std::size_t n = items.GetSize();
    for (std::size_t i = 0; i < n; ++i) {
        SceneDrawItem* anchor = items[i];
        if (anchor == nullptr || !anchor->skinnedMesh) {
            continue;
        }
        const Array<Matrix4>* bestPalette = BestPaletteForInstance(*anchor, items);
        if (bestPalette == nullptr || bestPalette->IsEmpty()) {
            continue;
        }
        SharedPtr<Array<Matrix4>> unified = MakeShared<Array<Matrix4>>(*bestPalette);
        for (std::size_t j = 0; j < n; ++j) {
            SceneDrawItem* peer = items[j];
            if (peer == nullptr || !SceneSkinnedDrawPalette::SameSkinnedDrawInstance(*anchor, *peer)) {
                continue;
            }
            peer->jointPalette = *bestPalette;
            peer->jointPaletteShared = unified;
        }
    }
}

std::uint32_t FindOrAddPaletteHandle(
        SceneRenderParams& params,
        const SharedPtr<Array<Matrix4>>& palette) noexcept {
    if (!palette || palette->IsEmpty()) {
        return SceneRenderParams::kInvalidSkinnedPaletteHandle;
    }
    for (std::uint32_t hi = 0; hi < static_cast<std::uint32_t>(params.skinnedSubmitPalettes.GetSize()); ++hi) {
        if (params.skinnedSubmitPalettes[hi].Get() == palette.Get()) {
            return hi;
        }
    }
    const std::uint32_t handle = static_cast<std::uint32_t>(params.skinnedSubmitPalettes.GetSize());
    params.skinnedSubmitPalettes.PushBack(palette);
    return handle;
}

void AssignPaletteHandles(SceneRenderParams& params, Array<SceneDrawItem*>& items) noexcept {
    params.skinnedSubmitPalettes.Clear();
    for (std::size_t i = 0; i < items.GetSize(); ++i) {
        SceneDrawItem* item = items[i];
        if (item == nullptr || !item->skinnedMesh || item->jointPalette.IsEmpty()) {
            continue;
        }
        SceneSkinnedDrawPalette::AttachSharedStorage(*item);
        if (!item->jointPaletteShared) {
            item->skinnedPaletteHandle = SceneRenderParams::kInvalidSkinnedPaletteHandle;
            continue;
        }
        item->skinnedPaletteHandle = FindOrAddPaletteHandle(params, item->jointPaletteShared);
    }
}

[[nodiscard]] const Array<Matrix4>* SearchSceneListsForInstancePalette(
        const SceneDrawItem& draw,
        const SceneRenderParams* sceneParams) noexcept {
    if (sceneParams == nullptr) {
        return nullptr;
    }
    Array<SceneDrawItem*> refs;
    CollectSkinnedDrawPointers(const_cast<SceneRenderParams&>(*sceneParams), refs);
    return BestPaletteForInstance(draw, refs);
}

}  // namespace

void SceneSkinnedDrawPalette::AttachSharedStorage(SceneDrawItem& item) noexcept {
    if (item.jointPalette.IsEmpty()) {
        return;
    }
    if (!item.jointPaletteShared) {
        item.jointPaletteShared = MakeShared<Array<Matrix4>>();
    }
    *item.jointPaletteShared = item.jointPalette;
}

void SceneSkinnedDrawPalette::MirrorSharedIntoLocal(SceneDrawItem& item) noexcept {
    if (item.jointPaletteShared && !item.jointPaletteShared->IsEmpty()) {
        item.jointPalette = *item.jointPaletteShared;
    }
}

void SceneSkinnedDrawPalette::AssignSubmitHandle(SceneRenderParams& params, SceneDrawItem& item) noexcept {
    AttachSharedStorage(item);
    if (!item.jointPaletteShared || item.jointPaletteShared->IsEmpty()) {
        item.skinnedPaletteHandle = SceneRenderParams::kInvalidSkinnedPaletteHandle;
        return;
    }
    item.skinnedPaletteHandle = static_cast<std::uint32_t>(params.skinnedSubmitPalettes.GetSize());
    params.skinnedSubmitPalettes.PushBack(item.jointPaletteShared);
}

void SceneSkinnedDrawPalette::FinalizeSkinnedPalettesForGpu(SceneRenderParams& params) noexcept {
    Array<SceneDrawItem*> items;
    CollectSkinnedDrawPointers(params, items);
    UnifySharedPalettesPerInstance(items);
    for (std::size_t i = 0; i < items.GetSize(); ++i) {
        if (items[i] != nullptr && items[i]->skinnedMesh) {
            MirrorSharedIntoLocal(*items[i]);
        }
    }
    AssignPaletteHandles(params, items);
}

bool SceneSkinnedDrawPalette::SameSkinnedDrawInstance(
        const SceneDrawItem& a,
        const SceneDrawItem& b) noexcept {
    if (!a.skinnedMesh || !b.skinnedMesh || a.skinnedMesh.Get() != b.skinnedMesh.Get()) {
        return false;
    }
    for (int i = 0; i < 16; ++i) {
        if (std::fabs(a.model.m[i] - b.model.m[i]) > 1.0e-5F) {
            return false;
        }
    }
    return true;
}

const Array<Matrix4>* SceneSkinnedDrawPalette::ResolveForDraw(
        const SceneDrawItem& draw,
        const SceneRenderParams* sceneParams,
        const Array<SceneDrawItem>& sceneDraws) noexcept {
    if (!draw.skinnedMesh) {
        return nullptr;
    }
    if (draw.jointPaletteShared && !draw.jointPaletteShared->IsEmpty()) {
        return draw.jointPaletteShared.Get();
    }
    if (sceneParams != nullptr && draw.skinnedPaletteHandle != SceneRenderParams::kInvalidSkinnedPaletteHandle &&
        draw.skinnedPaletteHandle < sceneParams->skinnedSubmitPalettes.GetSize()) {
        const SharedPtr<Array<Matrix4>>& stored = sceneParams->skinnedSubmitPalettes[draw.skinnedPaletteHandle];
        if (stored && !stored->IsEmpty()) {
            return stored.Get();
        }
    }
    if (!draw.jointPalette.IsEmpty()) {
        return &draw.jointPalette;
    }

    const Array<Matrix4>* best = SearchSceneListsForInstancePalette(draw, sceneParams);
    if (best != nullptr) {
        return best;
    }

    Array<SceneDrawItem*> refs;
    refs.Reserve(sceneDraws.GetSize());
    for (std::size_t di = 0; di < sceneDraws.GetSize(); ++di) {
        refs.PushBack(const_cast<SceneDrawItem*>(&sceneDraws[di]));
    }
    return BestPaletteForInstance(draw, refs);
}

}  // namespace Spark