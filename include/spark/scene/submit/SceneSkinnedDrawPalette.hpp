#pragma once

#include "spark/core/Array.hpp"
#include "spark/core/SharedPtr.hpp"
#include "spark/engine/SceneRenderParams.hpp"
#include "spark/math/Matrix4.hpp"

namespace Spark {

/** Shared palette + lookup for multi-submesh skinned instances (BrainStem + Fox, etc.). */
class SceneSkinnedDrawPalette final {
public:
    /** Allocate shared storage from filled <c>jointPalette</c> when non-empty. */
    static void AttachSharedStorage(SceneDrawItem& item) noexcept;

    /** Mirror shared storage into legacy <c>jointPalette</c> for tools/tests. */
    static void MirrorSharedIntoLocal(SceneDrawItem& item) noexcept;

    /** Register this draw's shared palette on <c>params.skinnedSubmitPalettes</c>. */
    static void AssignSubmitHandle(SceneRenderParams& params, SceneDrawItem& item) noexcept;

    /**
     * After sort/replicate: one <c>jointPaletteShared</c> per skinned instance (BrainStem submeshes) and a rebuilt
     * <c>skinnedSubmitPalettes</c> table for GPU upload (Fox + dense multi-draw scenes).
     */
    static void FinalizeSkinnedPalettesForGpu(SceneRenderParams& params) noexcept;

    [[nodiscard]] static bool SameSkinnedDrawInstance(const SceneDrawItem& a, const SceneDrawItem& b) noexcept;

    /**
     * Palette for GPU upload: prefers <c>jointPaletteShared</c>, then submit handle table, then local array,
     * then the largest palette among draws in <c>sceneDraws</c> for the same instance.
     */
    [[nodiscard]] static const Array<Matrix4>* ResolveForDraw(
            const SceneDrawItem& draw,
            const SceneRenderParams* sceneParams,
            const Array<SceneDrawItem>& sceneDraws) noexcept;
};

}  // namespace Spark