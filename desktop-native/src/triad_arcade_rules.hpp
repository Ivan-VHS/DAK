#pragma once

#include <cstdint>

namespace dak::games::triad {

struct State final {
    std::uint64_t tick = 0;
    std::int64_t score = 0;
    std::uint8_t lives = 3;
    std::uint16_t gateTick = 0;
    std::uint8_t lane = 1;
    std::int32_t acrobatY = 420;
    std::int32_t verticalVelocity = 0;
    std::int8_t gravity = 1;
    bool buttonWasDown = false;
    std::uint8_t combo = 0;
    bool orbitTargetActive = false;
    std::uint8_t orbitTargetHealth = 0;
    bool orbitCleared = false;
    std::uint8_t driftTicks = 0;
    std::uint8_t pulseFlashTicks = 0;
    std::uint8_t lastCleanMask = 0;
    std::uint8_t lastHitMask = 0;
    std::uint16_t circuitCount = 0;
    std::uint8_t speed = 8;
    std::uint8_t nitroCharge = 0;
    std::uint8_t nitroTicks = 0;
    std::uint16_t shieldTicks = 0;
    std::int64_t distance = 0;
};

inline constexpr std::uint32_t kTickRateHz = 60;
inline constexpr std::uint16_t kGateTicks = 120;
inline constexpr std::int32_t kFloorY = 690;
inline constexpr std::int32_t kCeilingY = 140;
inline constexpr std::uint8_t kMaximumCombo = 20;
inline constexpr std::int64_t kMaximumScore = 9'007'199'254'740'991LL;

inline constexpr std::uint8_t kOrbitMask = 1U;
inline constexpr std::uint8_t kRoadMask = 2U;
inline constexpr std::uint8_t kCircusMask = 4U;
inline constexpr std::uint8_t kAllCleanMask = kOrbitMask | kRoadMask | kCircusMask;

[[nodiscard]] State newGame() noexcept;
[[nodiscard]] std::uint8_t hazardLane(std::uint64_t gateIndex) noexcept;
[[nodiscard]] bool ceilingGate(std::uint64_t gateIndex) noexcept;
[[nodiscard]] bool bossGate(std::uint64_t gateIndex) noexcept;
[[nodiscard]] bool stateValid(const State &state) noexcept;
[[nodiscard]] State advance(State state, bool buttonDown) noexcept;

} // namespace dak::games::triad
