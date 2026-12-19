#pragma once

#include <cstdint>

namespace Afire {

/**
 * Logical gameplay / culling layer index on a <c>GameObject</c> (0–31).
 * Distinct from physics category bits and render-layer sorting ids.
 */
using LayerId = std::uint32_t;

inline constexpr LayerId kDefaultLayerId = 0;
inline constexpr LayerId kMaxLayerId = 31;

/**
 * Bitmask of <c>LayerId</c> values for queries and selective iteration.
 * Default constructed mask is empty (matches nothing); use <c>All()</c> for “any layer”.
 */
class LayerMask {
public:
    constexpr LayerMask() noexcept = default;
    explicit constexpr LayerMask(const std::uint32_t bitsIn) noexcept : bits(bitsIn) {}

    [[nodiscard]] static constexpr LayerMask None() noexcept { return LayerMask{0u}; }
    [[nodiscard]] static constexpr LayerMask All() noexcept { return LayerMask{0xFFFFFFFFu}; }

    [[nodiscard]] static constexpr LayerMask FromLayer(const LayerId layer) noexcept {
        return layer <= kMaxLayerId ? LayerMask{1u << layer} : LayerMask::None();
    }

    LayerMask& Include(const LayerId layer) noexcept {
        if (layer <= kMaxLayerId) {
            bits |= (1u << layer);
        }
        return *this;
    }

    LayerMask& Exclude(const LayerId layer) noexcept {
        if (layer <= kMaxLayerId) {
            bits &= ~(1u << layer);
        }
        return *this;
    }

    [[nodiscard]] bool Contains(const LayerId layer) const noexcept {
        return layer <= kMaxLayerId && (bits & (1u << layer)) != 0u;
    }

    [[nodiscard]] bool Intersects(const LayerMask other) const noexcept { return (bits & other.bits) != 0u; }

    [[nodiscard]] std::uint32_t GetBits() const noexcept { return bits; }
    [[nodiscard]] bool IsEmpty() const noexcept { return bits == 0u; }
    [[nodiscard]] bool IsAll() const noexcept { return bits == 0xFFFFFFFFu; }

    friend constexpr LayerMask operator|(const LayerMask a, const LayerMask b) noexcept {
        return LayerMask{a.bits | b.bits};
    }

    friend constexpr LayerMask operator&(const LayerMask a, const LayerMask b) noexcept {
        return LayerMask{a.bits & b.bits};
    }

    friend constexpr bool operator==(const LayerMask a, const LayerMask b) noexcept { return a.bits == b.bits; }
    friend constexpr bool operator!=(const LayerMask a, const LayerMask b) noexcept { return a.bits != b.bits; }

private:
    std::uint32_t bits = 0;
};

}  // namespace Afire
