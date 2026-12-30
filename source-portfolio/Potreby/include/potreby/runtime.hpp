#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>

namespace potreby {

using Tick = std::uint64_t;
inline constexpr std::uint32_t kSimulationRateHz = 60;
inline constexpr std::uint32_t kPrngAlgorithmVersion = 1;

struct InputFrame {
    bool move_left = false;
    bool move_right = false;
    bool attack = false;
    bool block = false;

    friend constexpr bool operator==(const InputFrame&, const InputFrame&) noexcept = default;
};

// Canonical input representation: opposing directions cancel, and block has
// deterministic priority over attack when both buttons arrive in one tick.
[[nodiscard]] constexpr InputFrame normalize_input(InputFrame input) noexcept {
    if (input.move_left && input.move_right) {
        input.move_left = false;
        input.move_right = false;
    }
    if (input.block) {
        input.attack = false;
    }
    return input;
}

// Uses scaled nanoseconds (elapsed_ns * 60), avoiding floating point and the
// rounding drift of repeatedly adding 16,666,667 ns.
class FixedStepAccumulator final {
public:
    using Duration = std::chrono::nanoseconds;
    static constexpr std::uint64_t kThreshold = 1'000'000'000ULL;

    template <typename StepFn>
    std::uint64_t advance(Duration elapsed, StepFn&& step) {
        if (elapsed.count() < 0) {
            throw std::invalid_argument("elapsed time cannot be negative");
        }
        const auto ns = static_cast<std::uint64_t>(elapsed.count());
        if (ns > (std::numeric_limits<std::uint64_t>::max() - scaled_accumulator_) /
                     kSimulationRateHz) {
            throw std::overflow_error("fixed-step accumulator overflow");
        }
        scaled_accumulator_ += ns * kSimulationRateHz;

        std::uint64_t executed = 0;
        while (scaled_accumulator_ >= kThreshold) {
            std::invoke(step);
            scaled_accumulator_ -= kThreshold;
            ++executed;
        }
        return executed;
    }

    [[nodiscard]] std::uint64_t remainder_scaled() const noexcept {
        return scaled_accumulator_;
    }

    void reset() noexcept { scaled_accumulator_ = 0; }

private:
    std::uint64_t scaled_accumulator_ = 0;
};

// PCG-XSH-RR 64/32. Algorithm and output sequence are frozen as version 1.
class DeterministicRng final {
public:
    explicit DeterministicRng(std::uint64_t seed = 0x853c49e6748fea9bULL) noexcept
        : state_{0}, increment_{(seed << 1U) | 1U} {
        (void)next_u32();
        state_ += seed;
        (void)next_u32();
    }

    [[nodiscard]] std::uint32_t next_u32() noexcept {
        const std::uint64_t old_state = state_;
        state_ = old_state * 6364136223846793005ULL + increment_;
        const std::uint32_t xorshifted = static_cast<std::uint32_t>(
            ((old_state >> 18U) ^ old_state) >> 27U);
        const std::uint32_t rotation = static_cast<std::uint32_t>(old_state >> 59U);
        return (xorshifted >> rotation) | (xorshifted << ((0U - rotation) & 31U));
    }

    [[nodiscard]] constexpr std::uint64_t state() const noexcept { return state_; }
    [[nodiscard]] constexpr std::uint64_t stream() const noexcept { return increment_; }
    [[nodiscard]] constexpr std::uint32_t algorithm_version() const noexcept {
        return kPrngAlgorithmVersion;
    }

private:
    std::uint64_t state_;
    std::uint64_t increment_;
};

} // namespace potreby
