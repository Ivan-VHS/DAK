#include "triad_arcade_rules.hpp"

#include <algorithm>
#include <cstdlib>

namespace dak::games::triad {
namespace {
constexpr std::int32_t kDangerFloorY = 560;
constexpr std::int32_t kDangerCeilingY = 270;
constexpr std::uint8_t kMaximumSpeed = 24;
constexpr std::uint8_t kNitroCapacity = 100;
constexpr std::uint8_t kNitroDurationTicks = 90;
constexpr std::uint16_t kShieldDurationTicks = 180;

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

void chargeNitro(State &state, std::uint8_t amount) noexcept
{
    const unsigned charged = static_cast<unsigned>(state.nitroCharge)
        + static_cast<unsigned>(amount);
    state.nitroCharge = static_cast<std::uint8_t>(
        std::min<unsigned>(kNitroCapacity, charged));
    if (state.nitroCharge == kNitroCapacity && state.nitroTicks == 0U) {
        state.nitroCharge = 0;
        state.nitroTicks = kNitroDurationTicks;
    }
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
        && state.speed >= 1U && state.speed <= kMaximumSpeed
        && state.nitroCharge <= kNitroCapacity
        && state.nitroTicks <= kNitroDurationTicks
        && state.shieldTicks <= kShieldDurationTicks
        && state.score >= 0 && state.score <= kMaximumScore
        && state.distance >= 0 && state.distance <= kMaximumScore;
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

    if (state.pulseFlashTicks > 0U) --state.pulseFlashTicks;
    if (state.driftTicks > 0U) --state.driftTicks;
    const bool nitroActiveThisTick = state.nitroTicks > 0U;
    if (state.nitroTicks > 0U) --state.nitroTicks;
    if (state.shieldTicks > 0U) --state.shieldTicks;

    // Automatic race acceleration continues even while the player is airborne.
    if (state.tick % 300U == 0U && state.speed < kMaximumSpeed) {
        ++state.speed;
    }
    const unsigned actualSpeed = static_cast<unsigned>(state.speed)
        + (nitroActiveThisTick ? 4U : 0U);
    state.distance = safeAdd(state.distance, static_cast<std::int64_t>(actualSpeed));
    state.score = safeAdd(state.score, static_cast<std::int64_t>(actualSpeed));

    // One rising edge performs radial fire, lane shift and gravity inversion together.
    if (pressed) {
        state.pulseFlashTicks = 8;
        state.lane = static_cast<std::uint8_t>((state.lane + 1U) % 3U);
        state.driftTicks = 18;
        state.gravity = static_cast<std::int8_t>(-state.gravity);
        state.verticalVelocity = static_cast<std::int32_t>(state.gravity) * 18;

        if (state.orbitTargetActive && state.orbitTargetHealth > 0U) {
            --state.orbitTargetHealth;
            if (state.orbitTargetHealth == 0U) {
                state.orbitTargetActive = false;
                state.orbitCleared = true;
            }
        }
    }

    // Circus inertia and rebounds remain live on every tick.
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

    // All three hazards spawn in the same gate. Every fifth gate carries a boss core.
    if (state.gateTick == 1U) {
        const std::uint64_t gateIndex = (state.tick - 1U) / kGateTicks;
        state.orbitTargetActive = true;
        state.orbitTargetHealth = bossGate(gateIndex) ? 3U : 1U;
        state.orbitCleared = false;
        state.lastCleanMask = 0;
        state.lastHitMask = 0;
    }

    // Score the three equal systems independently at one shared checkpoint.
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
            awardSystem(state, 110);
            const std::uint8_t charge = state.driftTicks > 0U ? 45U : 30U;
            chargeNitro(state, charge);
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
            state.combo = 0;
            // One shield absorbs one shared checkpoint, no matter how many layers were hit.
            if (state.shieldTicks > 0U) {
                state.shieldTicks = 0;
            } else if (state.lives > 0U) {
                --state.lives;
            }
        } else if (cleanMask == kAllCleanMask) {
            state.shieldTicks = kShieldDurationTicks;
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
