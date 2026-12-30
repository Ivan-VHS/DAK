#pragma once

#include <cstdint>

namespace dak::games::triad {

enum class Phase : std::uint8_t {
    Orbit = 0,
    Overdrive = 1,
    Circus = 2
};

struct State final {
    std::uint64_t tick = 0;
    std::int64_t score = 0;
    std::uint8_t lives = 3;
    Phase phase = Phase::Orbit;
    std::uint16_t phaseTick = 0;
    std::uint8_t lane = 1;
    std::int32_t acrobatY = 420;
    std::int32_t verticalVelocity = 0;
    std::int8_t gravity = 1;
    bool buttonWasDown = false;
    bool orbitTargetActive = false;
    std::uint8_t orbitTargetHealth = 0;
    std::uint8_t combo = 0;
    std::uint8_t driftTicks = 0;
    std::uint8_t pulseFlashTicks = 0;
    std::uint16_t circuitCount = 0;
};

inline constexpr std::uint32_t kTickRateHz = 60;
inline constexpr std::uint16_t kPhaseTicks = 1080;
inline constexpr std::uint16_t kHazardPeriodTicks = 120;
inline constexpr std::int64_t kMaximumScore = 9'007'199'254'740'991LL;

[[nodiscard]] State newGame() noexcept;
[[nodiscard]] Phase phaseForTick(std::uint64_t tick) noexcept;
[[nodiscard]] bool stateValid(const State &state) noexcept;
[[nodiscard]] State advance(State state, bool buttonDown) noexcept;

} // namespace dak::games::triad
