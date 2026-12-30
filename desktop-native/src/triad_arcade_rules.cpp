#include "triad_arcade_rules.hpp"

#include <algorithm>
#include <cstdlib>

namespace dak::games::triad {
namespace {
constexpr std::int32_t kDangerFloorY = 560;
constexpr std::int32_t kDangerCeilingY = 270;

std::int64_t safeAdd(std::int64_t left, std::int64_t right) noexcept
{
    if (right > 0 && left > kMaximumScore - right) return kMaximumScore;
    return left + right;
}

void awardSystem(State &state, std::int64_t base) noexcept
{
    state.combo = static_cast<std::uint8_t>(
        std::min<int>(kMaximumCombo, static_cast<int>(state.combo) + 1));
    state.score = safeAdd(
        state.score, base + static_cast<std::int64_t>(state.combo) * 10);
}

} // namespace

State newGame() noexcept
{
    return State{};
}

std::uint8_t hazardLane(std::uint64_t gateIndex) noexcept
{
    return static_cast<std::uint8_t>((gateIndex * 2U + 1U) % 3U);
}

bool ceilingGate(std::uint64_t gateIndex) noexcept
{
    return (gateIndex % 2U) == 0U;
}

bool bossGate(std::uint64_t gateIndex) noexcept
{
    return (gateIndex % 5U) == 4U;
}

bool stateValid(const State &state) noexcept
{
    return state.lives <= 3
        && state.gateTick == state.tick % kGateTicks
        && state.lane <= 2
        && (state.gravity == 1 || state.gravity == -1)
        && state.acrobatY >= kCeilingY
        && state.acrobatY <= kFloorY
        && state.combo <= kMaximumCombo
        && state.orbitTargetHealth <= 3
        && state.driftTicks <= 18
        && state.pulseFlashTicks <= 8
        && (state.lastCleanMask & static_cast<std::uint8_t>(~kAllCleanMask)) == 0
        && (state.lastHitMask & static_cast<std::uint8_t>(~kAllCleanMask)) == 0
        && (!state.orbitTargetActive || state.orbitTargetHealth > 0)
        && (state.orbitTargetActive || state.orbitTargetHealth == 0)
        && state.score >= 0
        && state.score <= kMaximumScore;
}

State advance(State state, bool buttonDown) noexcept
{
    if (!stateValid(state) || state.lives == 0
        || state.tick >= static_cast<std::uint64_t>(kMaximumScore)) {
        return state;
    }

    const bool pressed = buttonDown && !state.buttonWasDown;
    state.buttonWasDown = buttonDown;
    ++state.tick;
    state.gateTick = static_cast<std::uint16_t>(state.tick % kGateTicks);
    state.score = safeAdd(state.score, 1);

    if (state.pulseFlashTicks > 0) --state.pulseFlashTicks;
    if (state.driftTicks > 0) --state.driftTicks;

    // One PULSE executes all three original actions on the same simulation tick.
    if (pressed) {
        state.pulseFlashTicks = 8;
        state.lane = static_cast<std::uint8_t>((state.lane + 1U) % 3U);
        state.driftTicks = 18;
        state.gravity = static_cast<std::int8_t>(-state.gravity);
        state.verticalVelocity = static_cast<std::int32_t>(state.gravity) * 18;

        if (state.orbitTargetActive && state.orbitTargetHealth > 0) {
            --state.orbitTargetHealth;
            if (state.orbitTargetHealth == 0) {
                state.orbitTargetActive = false;
                state.orbitCleared = true;
            }
        }
    }

    // Circus motion is always live, not a separate mode.
    state.verticalVelocity = std::clamp(
        state.verticalVelocity + static_cast<std::int32_t>(state.gravity), -12, 12);
    state.acrobatY += state.verticalVelocity;

    if (state.acrobatY >= kFloorY) {
        state.acrobatY = kFloorY;
        state.verticalVelocity = -(std::abs(state.verticalVelocity) * 3 / 4);
    } else if (state.acrobatY <= kCeilingY) {
        state.acrobatY = kCeilingY;
        state.verticalVelocity = std::abs(state.verticalVelocity) * 3 / 4;
    }

    // A new shared gate spawns all three threats together.
    if (state.gateTick == 1U) {
        const std::uint64_t gateIndex = (state.tick - 1U) / kGateTicks;
        state.orbitTargetActive = true;
        state.orbitTargetHealth = bossGate(gateIndex) ? 3U : 1U;
        state.orbitCleared = false;
        state.lastCleanMask = 0;
        state.lastHitMask = 0;
    }

    // The ring closes: resolve the orbit, road and circus challenges together.
    if (state.gateTick == 0U) {
        const std::uint64_t gateIndex = (state.tick - 1U) / kGateTicks;
        std::uint8_t cleanMask = 0;
        std::uint8_t hitMask = 0;

        if (state.orbitCleared) {
            cleanMask = static_cast<std::uint8_t>(cleanMask | kOrbitMask);
            awardSystem(state, bossGate(gateIndex) ? 180 : 110);
        } else {
            hitMask = static_cast<std::uint8_t>(hitMask | kOrbitMask);
        }

        if (state.lane != hazardLane(gateIndex)) {
            cleanMask = static_cast<std::uint8_t>(cleanMask | kRoadMask);
            awardSystem(state, state.driftTicks > 0 ? 150 : 110);
        } else {
            hitMask = static_cast<std::uint8_t>(hitMask | kRoadMask);
        }

        const bool circusUnsafe = ceilingGate(gateIndex)
            ? state.acrobatY < kDangerCeilingY
            : state.acrobatY > kDangerFloorY;
        if (!circusUnsafe) {
            cleanMask = static_cast<std::uint8_t>(cleanMask | kCircusMask);
            awardSystem(state, 110);
        } else {
            hitMask = static_cast<std::uint8_t>(hitMask | kCircusMask);
        }

        state.lastCleanMask = cleanMask;
        state.lastHitMask = hitMask;
        if (hitMask != 0U) {
            if (state.lives > 0U) --state.lives;
            state.combo = 0;
        }

        state.orbitTargetActive = false;
        state.orbitTargetHealth = 0;
        state.orbitCleared = false;
        if ((gateIndex + 1U) % 5U == 0U && state.circuitCount < 65535U) {
            ++state.circuitCount;
        }
    }

    return state;
}

} // namespace dak::games::triad
