#include "afire/core/SimulationRng.hpp"

namespace Afire {
namespace {

[[nodiscard]] std::uint64_t SplitMix64(std::uint64_t& z) noexcept {
    z += 0x9E3779B97F4A7C15ull;
    std::uint64_t result = z;
    result = (result ^ (result >> 30)) * 0xBF58476D1CE4E5B9ull;
    result = (result ^ (result >> 27)) * 0x94D049BB133111EBull;
    return result ^ (result >> 31);
}

}  // namespace

void SimulationRng::Seed(const std::uint64_t seed) noexcept {
    state = seed;
    // Warm the stream so small seed differences avalanche.
    (void)NextU64();
    (void)NextU64();
}

SimulationRng SimulationRng::Fork(const std::uint64_t streamId) const noexcept {
    SimulationRng child{};
    child.state = state ^ (streamId + 0xA24BAED4963EE407ull);
    (void)child.NextU64();
    return child;
}

std::uint32_t SimulationRng::NextU32() noexcept {
    return static_cast<std::uint32_t>(NextU64() >> 32);
}

std::uint64_t SimulationRng::NextU64() noexcept {
    return SplitMix64(state);
}

float SimulationRng::NextFloat01() noexcept {
    const std::uint32_t bits = NextU32() >> 8;
    return static_cast<float>(bits) * (1.0F / 16777216.0F);
}

std::uint32_t SimulationRng::NextBounded(const std::uint32_t maxExclusive) noexcept {
    if (maxExclusive == 0u) {
        return 0u;
    }
    // Rejection sampling avoids modulo bias for non-power-of-two ranges.
    const std::uint32_t threshold = static_cast<std::uint32_t>(-maxExclusive) % maxExclusive;
    for (;;) {
        const std::uint32_t value = NextU32();
        if (value >= threshold) {
            return value % maxExclusive;
        }
    }
}

}  // namespace Afire
