#pragma once

#include <cstdint>

namespace Spark {

/**
 * Seedable deterministic RNG for simulation / encounters (OPEN_WORLD A4 / A5).
 * Uses a 64-bit SplitMix-style advance with a 32-bit xorshift output mix — not for crypto.
 * Copy freely; call <c>Fork</c> for independent streams (e.g. per encounter).
 */
class SimulationRng {
public:
    SimulationRng() noexcept = default;
    explicit SimulationRng(const std::uint64_t seed) noexcept { Seed(seed); }

    void Seed(std::uint64_t seed) noexcept;

    [[nodiscard]] std::uint64_t GetState() const noexcept { return state; }

    /** Derives a child stream from this generator without advancing the parent. */
    [[nodiscard]] SimulationRng Fork(std::uint64_t streamId) const noexcept;

    [[nodiscard]] std::uint32_t NextU32() noexcept;
    [[nodiscard]] std::uint64_t NextU64() noexcept;

    /** Uniform in [0, 1). */
    [[nodiscard]] float NextFloat01() noexcept;

    /** Uniform integer in [0, maxExclusive). Returns 0 when maxExclusive is 0. */
    [[nodiscard]] std::uint32_t NextBounded(std::uint32_t maxExclusive) noexcept;

private:
    std::uint64_t state = 0x9E3779B97F4A7C15ull;
};

}  // namespace Spark
