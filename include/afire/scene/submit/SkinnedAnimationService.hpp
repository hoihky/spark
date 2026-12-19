#pragma once

#include "afire/animation/SkeletonPaletteCache.hpp"
#include "afire/core/Array.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/math/Transform.hpp"
#include "afire/scene/submit/SkinnedAnimationBudget.hpp"
#include "afire/scene/submit/SkinnedPaletteResolver.hpp"

#include <cstdint>

namespace Afire {

class AnimatorComponent;
class GameObject;
class GameWorld;
class SkinnedAnimationBudgetComponent;
class SkinnedMeshComponent;

/**
 * Per-world skinned animation performance coordinator (cache + submit budget).
 */
class SkinnedAnimationService {
public:
    void BeginSubmitFrame(std::uint32_t frameIndex) noexcept;
    void ApplyBudgetPolicy(const SkinnedAnimationBudgetComponent& policy) noexcept;
    void ResetPolicyToDefaults() noexcept;

    [[nodiscard]] bool TryResolvePalette(
            const SkinnedMeshComponent& mesh,
            const AnimatorComponent* animator,
            Array<Matrix4>& outPalette,
            std::uint32_t paletteMax,
            std::uint32_t paletteUpdateStride = 1U);

    [[nodiscard]] bool TryResolvePalette(
            GameObject* owner,
            const Matrix4& ownerWorld,
            GameWorld& world,
            const SkinnedMeshComponent& mesh,
            const AnimatorComponent* animator,
            Array<Matrix4>& outPalette,
            std::uint32_t paletteMax,
            std::uint32_t paletteUpdateStride = 1U);

    [[nodiscard]] SkeletonPaletteCache& GetPaletteCache() noexcept { return paletteCache; }
    [[nodiscard]] const SkeletonPaletteCache& GetPaletteCache() const noexcept { return paletteCache; }

    [[nodiscard]] SkinnedAnimationBudget& GetBudget() noexcept { return budget; }
    [[nodiscard]] const SkinnedAnimationBudget& GetBudget() const noexcept { return budget; }

private:
    SkeletonPaletteCache paletteCache{};
    SkinnedAnimationBudget budget{};
    SkinnedPaletteResolver resolver{budget, paletteCache};
    std::uint32_t submitFrameIndex = 0;
};

}  // namespace Afire
