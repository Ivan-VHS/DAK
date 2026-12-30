#include "triad_arcade_rules.hpp"

#include <algorithm>
#include <cstdlib>

namespace dak::games::triad {
namespace {

constexpr std::int32_t kFloorY = 690;
constexpr std::int32_t kCeilingY = 140;
constexpr std::int32_t kDangerFloorY = 560;
constexpr std::int32_t kDangerCeilingY = 270;
constexpr std::uint8_t kMaximumCombo = 20;

std::int64_t safeAdd(std::int64_t left, std::int64_t right) noexcept
{
    if (right > 0 && left > kMaximumScore - right) return kMaximumScore;
    return left + right;
}

void awardGate(State &state, std::int64_t base) noexcept
{
    state.combo = static_cast<std::uint8_t>(
        std::min<int>(kMaximumCombo, static_cast<int>(state.combo) + 1));
    const auto multiplier = static_cast<std::int64_t>(state.combo) * 10;
    state.score = safeAdd(state.score, base + multiplier);
}

void takeHit(State &state) noexcept
{
    if (state.lives > 0) --state.lives;
    state.combo = 0;
}

void resetPhase(State &state, Phase phase) noexcept
{
    state.phase = phase;
    state.phaseTick = 0;
    state.lane = 1;
    state.acrobatY = 420;
    state.verticalVelocity = 0;
    state.gravity = 1;
    state.orbitTargetActive = false;
    state.orbitTargetHealth = 0;
    state.driftTicks = 0;
    state.pulseFlashTicks = 0;
}

} // namespace

State newGame() noexcept
{
    return State{};
}

Phase phaseForTick(std::uint64_t tick) noexcept
{
    const auto phaseIndex = static_cast<unsigned>((tick / kPhaseTicks) % 3U);
    return static_cast<Phase>(phaseIndex);
}

bool stateValid(const State &state) noexcept
{
    return state.lives <= 3
        && state.lane <= 2
        && (state.gravity == 1 || state.gravity == -1)
        && state.acrobatY >= kCeilingY
        && state.acrobatY <= kFloorY
        && state.phaseTick < kPhaseTicks
        && static_cast<unsigned>(state.phase) <= static_cast<unsigned>(Phase::Circus)
        && state.combo <= kMaximumCombo
        && state.orbitTargetHealth <= 3
        && state.driftTicks <= 18
        && state.score >= 0
        && state.score <= kMaximumScore;
}

State advance(State state, bool buttonDown) noexcept
{
    if (!stateValid(state) || state.lives == 0) return state;

    const bool pressed = buttonDown && !state.buttonWasDown;
    state.buttonWasDown = buttonDown;
    ++state.tick;

    const Phase nextPhase = phaseForTick(state.tick);
    if (nextPhase != state.phase) {
        resetPhase(state, nextPhase);
        if (nextPhase == Phase::Orbit) {
            ++state.circuitCount;
        }
    }

    state.phaseTick = static_cast<std::uint16_t>(state.tick % kPhaseTicks);
    state.score = safeAdd(state.score, 1);

    if (state.pulseFlashTicks > 0) --state.pulseFlashTicks;
    if (state.driftTicks > 0) --state.driftTicks;

    switch (state.phase) {
    case Phase::Orbit: {
        const auto beat = static_cast<std::uint16_t>(
            state.phaseTick % kHazardPeriodTicks);

        if (state.phaseTick > 0 && beat == 1) {
            state.orbitTargetActive = true;
            const auto segment = state.phaseTick / kHazardPeriodTicks;
            state.orbitTargetHealth = (segment % 5U == 0U) ? 3U : 1U;
        }

        if (pressed) {
            state.pulseFlashTicks = 8;
            if (state.orbitTargetActive && state.orbitTargetHealth > 0) {
                --state.orbitTargetHealth;
                if (state.orbitTargetHealth == 0) {
                    state.orbitTargetActive = false;
                    awardGate(state, 100);
                }
            } else {
                state.combo = 0;
            }
        }

        if (state.phaseTick > 0 && beat == 0) {
            if (state.orbitTargetActive) takeHit(state);
            state.orbitTargetActive = false;
            state.orbitTargetHealth = 0;
        }
        break;
    }
    case Phase::Overdrive: {
        if (pressed) {
            state.lane = static_cast<std::uint8_t>((state.lane + 1U) % 3U);
            state.driftTicks = 18;
        }

        if (state.phaseTick > 0
            && state.phaseTick % kHazardPeriodTicks == 0) {
            const auto segment = state.phaseTick / kHazardPeriodTicks;
            const auto hazardLane = static_cast<std::uint8_t>((segment * 2U + 1U) % 3U);
            if (state.lane == hazardLane) {
                takeHit(state);
            } else {
                awardGate(state, 100 + (state.driftTicks > 0 ? 35 : 0));
            }
        }
        break;
    }
    case Phase::Circus: {
        if (pressed) {
            state.gravity = static_cast<std::int8_t>(-state.gravity);
            state.verticalVelocity = static_cast<std::int32_t>(state.gravity) * 18;
        }

        state.verticalVelocity = std::clamp(
            state.verticalVelocity + static_cast<std::int32_t>(state.gravity),
            -12, 12);
        state.acrobatY += state.verticalVelocity;

        if (state.acrobatY >= kFloorY) {
            state.acrobatY = kFloorY;
            state.verticalVelocity = -(std::abs(state.verticalVelocity) * 3 / 4);
        } else if (state.acrobatY <= kCeilingY) {
            state.acrobatY = kCeilingY;
            state.verticalVelocity = std::abs(state.verticalVelocity) * 3 / 4;
        }

        if (state.phaseTick > 0
            && state.phaseTick % kHazardPeriodTicks == 0) {
            const auto segment = state.phaseTick / kHazardPeriodTicks;
            const bool ceilingGate = (segment % 2U) == 1U;
            const bool unsafe = ceilingGate
                ? state.acrobatY < kDangerCeilingY
                : state.acrobatY > kDangerFloorY;

            if (unsafe) {
                takeHit(state);
            } else {
                awardGate(state, 100);
            }
        }
        break;
    }
    }

    return state;
}

} // namespace dak::games::triad
