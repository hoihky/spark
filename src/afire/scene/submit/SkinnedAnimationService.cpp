#include "afire/scene/submit/SkinnedAnimationService.hpp"

#include "afire/core/Array.hpp"
#include "afire/ecs/components/animation/SkinnedAnimationBudgetComponent.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/core/GameWorld.hpp"

namespace Afire {

void SkinnedAnimationService::BeginSubmitFrame(const std::uint32_t frameIndex) noexcept {
    submitFrameIndex = frameIndex;
    resolver.SetSubmitFrameIndex(frameIndex);
    budget.BeginFrame();
    paletteCache.BeginFrame(frameIndex);
}

void SkinnedAnimationService::ApplyBudgetPolicy(const SkinnedAnimationBudgetComponent& policy) noexcept {
    budget.SetMaxPaletteUpdatesPerFrame(policy.GetMaxPaletteUpdatesPerFrame());
    budget.SetMaxSkinnedDrawsPerFrame(policy.GetMaxSkinnedDrawsPerFrame());
    paletteCache.SetEnabled(policy.IsPaletteCacheEnabled());
    paletteCache.SetQuantizationHz(policy.GetPaletteQuantizationHz());
}

void SkinnedAnimationService::ResetPolicyToDefaults() noexcept {
    budget.SetMaxPaletteUpdatesPerFrame(0);
    budget.SetMaxSkinnedDrawsPerFrame(0);
    paletteCache.SetEnabled(false);
    paletteCache.SetQuantizationHz(30.0F);
}

bool SkinnedAnimationService::TryResolvePalette(
        const SkinnedMeshComponent& mesh,
        const AnimatorComponent* animator,
        Array<Matrix4>& outPalette,
        const std::uint32_t paletteMax,
        const std::uint32_t paletteUpdateStride) {
    return resolver.TryResolve(mesh, animator, outPalette, paletteMax, paletteUpdateStride);
}

bool SkinnedAnimationService::TryResolvePalette(
        GameObject* owner,
        const Matrix4& ownerWorld,
        GameWorld& world,
        const SkinnedMeshComponent& mesh,
        const AnimatorComponent* animator,
        Array<Matrix4>& outPalette,
        const std::uint32_t paletteMax,
        const std::uint32_t paletteUpdateStride) {
    return resolver.TryResolve(
            owner, ownerWorld, world, mesh, animator, outPalette, paletteMax, paletteUpdateStride);
}

}  // namespace Afire
