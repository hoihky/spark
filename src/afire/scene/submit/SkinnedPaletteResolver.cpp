#include "afire/scene/submit/SkinnedPaletteResolver.hpp"

#include "afire/animation/Skeleton.hpp"
#include "afire/animation/SkeletonPaletteCache.hpp"
#include "afire/animation/SkeletonPaletteCacheKey.hpp"
#include "afire/ecs/components/animation/AnimatorComponent.hpp"
#include "afire/ecs/components/rendering/SkinnedMeshComponent.hpp"
#include "afire/ecs/GameObject.hpp"
#include "afire/core/SharedPtr.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/submit/SkinnedAnimationBudget.hpp"
#include "afire/scene/submit/SkinnedIkService.hpp"

#include <cmath>

namespace Afire {

namespace {

constexpr float kPausedAnimatorSpeedEpsilon = 1.0e-4F;

[[nodiscard]] bool ShouldSampleAnimatorPose(const AnimatorComponent* animator) noexcept {
    if (animator == nullptr || !animator->GetSkeleton()) {
        return false;
    }
    if (animator->IsCrossfading() || animator->IsLocomotionBlending()) {
        return true;
    }
    return std::fabs(animator->GetSpeed()) > kPausedAnimatorSpeedEpsilon;
}

}  // namespace

SkinnedPaletteResolver::SkinnedPaletteResolver(
        SkinnedAnimationBudget& inBudget,
        SkeletonPaletteCache& inPaletteCache) noexcept
        : budget(inBudget), paletteCache(inPaletteCache) {}

bool SkinnedPaletteResolver::ShouldRefreshPaletteThisFrame(const std::uint32_t paletteUpdateStride) const noexcept {
    if (paletteUpdateStride <= 1U) {
        return true;
    }
    return (submitFrameIndex % paletteUpdateStride) == 0U;
}

void SkinnedPaletteResolver::FillBindPose(
        const SkinnedMeshComponent& mesh,
        const AnimatorComponent* animator,
        Array<Matrix4>& outPalette,
        const std::uint32_t paletteMax) const {
    if (animator != nullptr && animator->GetSkeleton()) {
        animator->GetSkeleton()->BuildBindPosePalette(outPalette.GetData(), paletteMax);
        return;
    }
    if (const SharedPtr<Skeleton>& skeleton = mesh.GetSkeleton()) {
        skeleton->BuildBindPosePalette(outPalette.GetData(), paletteMax);
    }
}

bool SkinnedPaletteResolver::TryResolveAnimatedPalette(
        const SkinnedMeshComponent& mesh,
        const AnimatorComponent* animator,
        Array<Matrix4>& outPalette,
        const std::uint32_t paletteMax,
        const std::uint32_t paletteUpdateStride) {
    if (animator != nullptr && animator->GetSkeleton() && !ShouldSampleAnimatorPose(animator)) {
        FillBindPose(mesh, animator, outPalette, paletteMax);
        return true;
    }

    if (animator != nullptr && animator->GetSkeleton()) {
        cacheKey.CaptureFromAnimator(*animator, paletteCache.GetQuantizationHz());
        if (paletteCache.IsEnabled() && paletteCache.TryCopy(cacheKey, outPalette)) {
            const std::uint32_t expectedJoints = animator->GetSkeleton()->GetJointCount();
            if (outPalette.GetSize() == expectedJoints) {
                budget.RecordPaletteCacheHit();
                return true;
            }
            outPalette.Resize(expectedJoints);
        }

        if (!ShouldRefreshPaletteThisFrame(paletteUpdateStride)) {
            FillBindPose(mesh, animator, outPalette, paletteMax);
            budget.RecordBindPoseFallback();
            return true;
        }

        if (budget.CanComputePalette() && budget.ConsumePaletteUpdate()) {
            Array<Transform> pose;
            if (animator->TrySampleEvaluatedPose(pose)) {
                animator->GetSkeleton()->BuildPaletteFromPose(pose, outPalette.GetData(), paletteMax);
                paletteCache.Store(cacheKey, outPalette);
                return true;
            }
            FillBindPose(mesh, animator, outPalette, paletteMax);
            budget.RecordBindPoseFallback();
            return true;
        }

        FillBindPose(mesh, animator, outPalette, paletteMax);
        budget.RecordBindPoseFallback();
        return true;
    }

    FillBindPose(mesh, animator, outPalette, paletteMax);
    return true;
}

bool SkinnedPaletteResolver::TryResolve(
        const SkinnedMeshComponent& mesh,
        const AnimatorComponent* animator,
        Array<Matrix4>& outPalette,
        const std::uint32_t paletteMax,
        const std::uint32_t paletteUpdateStride) {
    if (paletteMax == 0 || !mesh.GetMesh()) {
        return false;
    }
    if (!budget.CanSubmitSkinnedDraw()) {
        return false;
    }

    const std::uint32_t jointCount = animator != nullptr && animator->GetSkeleton()
            ? animator->GetSkeleton()->GetJointCount()
            : (mesh.GetSkeleton() ? mesh.GetSkeleton()->GetJointCount() : 0U);
    if (jointCount == 0 || jointCount > paletteMax) {
        return false;
    }
    outPalette.Resize(jointCount);

    if (!TryResolveAnimatedPalette(mesh, animator, outPalette, paletteMax, paletteUpdateStride)) {
        return false;
    }
    return budget.ConsumeSkinnedDraw();
}

bool SkinnedPaletteResolver::TryResolve(
        GameObject* owner,
        const Matrix4& ownerWorld,
        GameWorld& world,
        const SkinnedMeshComponent& mesh,
        const AnimatorComponent* animator,
        Array<Matrix4>& outPalette,
        const std::uint32_t paletteMax,
        const std::uint32_t paletteUpdateStride) {
    if (owner == nullptr || !SkinnedIkService::ObjectUsesIk(*owner)) {
        return TryResolve(mesh, animator, outPalette, paletteMax, paletteUpdateStride);
    }

    if (paletteMax == 0 || !mesh.GetMesh()) {
        return false;
    }
    if (!budget.CanSubmitSkinnedDraw()) {
        return false;
    }

    const std::uint32_t jointCount = animator != nullptr && animator->GetSkeleton()
            ? animator->GetSkeleton()->GetJointCount()
            : (mesh.GetSkeleton() ? mesh.GetSkeleton()->GetJointCount() : 0U);
    if (jointCount == 0 || jointCount > paletteMax) {
        return false;
    }
    outPalette.Resize(jointCount);

    if (animator == nullptr || !animator->GetSkeleton()) {
        FillBindPose(mesh, animator, outPalette, paletteMax);
        return budget.ConsumeSkinnedDraw();
    }

    if (!ShouldRefreshPaletteThisFrame(paletteUpdateStride)) {
        FillBindPose(mesh, animator, outPalette, paletteMax);
        budget.RecordBindPoseFallback();
        return budget.ConsumeSkinnedDraw();
    }

    if (!budget.CanComputePalette() || !budget.ConsumePaletteUpdate()) {
        FillBindPose(mesh, animator, outPalette, paletteMax);
        budget.RecordBindPoseFallback();
        return budget.ConsumeSkinnedDraw();
    }

    Array<Transform> pose;
    if (!animator->TrySampleEvaluatedPose(pose)) {
        FillBindPose(mesh, animator, outPalette, paletteMax);
        return budget.ConsumeSkinnedDraw();
    }

    world.GetSkinnedIkService().ApplyToPose(*owner, ownerWorld, *animator, pose);
    animator->GetSkeleton()->BuildPaletteFromPose(pose, outPalette.GetData(), paletteMax);
    return budget.ConsumeSkinnedDraw();
}

}  // namespace Afire
