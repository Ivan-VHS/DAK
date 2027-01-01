#include "dak/arcade1b/fusion.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s (line %d)\n", message, __LINE__); \
        return 1; \
    } \
} while (0)

static int run_determinism_case(DakFusionGameKind kind)
{
    DakFusionState left;
    DakFusionState right;
    DakFusionInput input;
    uint64_t left_digest = 0U;
    uint64_t right_digest = 0U;
    uint32_t tick;

    CHECK(dak_fusion_state_init(&left, kind, UINT64_C(0xC0FFEE1234)) == DAK_FUSION_OK,
          "left state initialization");
    CHECK(dak_fusion_state_init(&right, kind, UINT64_C(0xC0FFEE1234)) == DAK_FUSION_OK,
          "right state initialization");

    for (tick = 0U; tick < 5000U; ++tick) {
        input.pressed = (tick % 47U == 1U) ? 1U : 0U;
        input.held = (tick % 83U < 12U) ? 1U : 0U;
        input.dt_ticks = 1U;
        input.reserved = 0U;

        if (left.outcome == (uint32_t)DAK_FUSION_RUNNING) {
            CHECK(dak_fusion_step(&left, &input) == DAK_FUSION_OK,
                  "left deterministic step");
            CHECK(dak_fusion_step(&right, &input) == DAK_FUSION_OK,
                  "right deterministic step");
        }

        CHECK(dak_fusion_state_digest(&left, &left_digest) == DAK_FUSION_OK,
              "left state digest");
        CHECK(dak_fusion_state_digest(&right, &right_digest) == DAK_FUSION_OK,
              "right state digest");
        CHECK(left_digest == right_digest, "equal seeds and inputs must remain identical");
        CHECK(left.tick_index == right.tick_index, "tick count parity");
        CHECK(left.orbit_angle_q16 == right.orbit_angle_q16, "orbit parity");
        CHECK(left.phase_layer == right.phase_layer, "phase parity");
        CHECK(left.hull <= 1000U && left.heat <= 1000U, "bounded player resources");

        if (left.outcome != (uint32_t)DAK_FUSION_RUNNING) break;
    }
    return 0;
}

static int test_integrated_controls(void)
{
    DakFusionState state;
    DakFusionInput input = {0U, 0U, 1U, 0U};
    int32_t speed_before_release;
    uint32_t tick;

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_AETHER_RELAY, UINT64_C(0x112233445566)) == DAK_FUSION_OK,
        "integrated-control state initialization");

    for (tick = 0U; tick < 47U; ++tick) {
        CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
              "advance to deterministic beat");
    }

    input.pressed = 1U;
    input.held = 1U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "on-beat charge input");
    CHECK(state.pulse_chain == 1U, "beat builds the pulse chain");
    CHECK(state.phase_layer == 1U, "same beat shifts the orbital phase");

    input.pressed = 0U;
    for (tick = 0U; tick < 19U; ++tick) {
        CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
              "hold builds tether charge");
    }
    CHECK(state.ghost_ticks > 0U, "sustained charge creates a temporary phase slip");
    CHECK(state.charge > 0U, "tether stores impulse energy");

    speed_before_release = state.orbit_speed_q16;
    input.held = 0U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "release converts stored charge into orbital impulse");
    CHECK(state.charge == 0U, "release consumes stored charge");
    CHECK(state.orbit_speed_q16 > speed_before_release,
          "release accelerates the same orbit controlled by pulse timing");
    CHECK(state.was_held == 0U, "released input edge is cleared");
    return 0;
}

static uint32_t expected_boss_angle(uint64_t seed, uint64_t tick)
{
    const uint32_t seed_part =
        (uint32_t)((seed ^ UINT64_C(0xA11CE5EED)) >> 19U);
    const uint32_t tick_part =
        (uint32_t)((tick % DAK_FUSION_FULL_TURN) * UINT64_C(71));
    return (seed_part + tick_part) % DAK_FUSION_FULL_TURN;
}
static uint32_t expected_attack_angle(uint64_t seed, uint64_t tick)
{
    const uint32_t seed_part =
        (uint32_t)((seed ^ UINT64_C(0xF1E1D5)) >> 23U);
    const uint32_t tick_part =
        (uint32_t)((tick % DAK_FUSION_FULL_TURN) * UINT64_C(127));
    return (seed_part + tick_part) % DAK_FUSION_FULL_TURN;
}

static int test_boss_phase_lock(void)
{
    const uint64_t seed = UINT64_C(1);
    DakFusionState state;
    DakFusionInput input = {1U, 0U, 1U, 0U};
    const uint32_t boss_angle = expected_boss_angle(seed, 48U);

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "phase-lock state initialization");
    state.tick_index = 47U;
    state.orbit_angle_q16 = (int32_t)boss_angle;
    state.phase_layer = 1U;
    state.boss_phase = 0U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "phase-locked boss strike step");
    CHECK(state.phase_layer == 0U,
          "beat pulse must shift into the Warden's vulnerable phase");
    CHECK(state.boss_hp == 5U,
          "matching phase and orbital intercept must damage the Warden");

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "phase-mismatch state initialization");
    state.tick_index = 47U;
    state.orbit_angle_q16 = (int32_t)boss_angle;
    state.phase_layer = 0U;
    state.boss_phase = 0U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "phase-mismatch boss strike step");
    CHECK(state.phase_layer == 1U,
          "beat pulse must still shift the player phase");
    CHECK(state.boss_hp == 6U,
          "wrong post-pulse phase must not damage the Warden");
    return 0;
}

static int test_warden_attack_telegraph_contract(void)
{
    const uint64_t seed = UINT64_C(0xC0FFEE);
    const uint32_t attack_angle = expected_attack_angle(seed, 36U);
    DakFusionState state;
    DakFusionInput input = {0U, 0U, 1U, 0U};

    CHECK(DAK_FUSION_WARDEN_ATTACK_INTERVAL_TICKS == 36U,
          "host telegraph and simulation share the 36-tick strike cadence");
    CHECK(dak_fusion_state_init(&state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
          "Warden attack state initialization");
    state.tick_index = 34U;
    state.orbit_speed_q16 = 0;
    state.orbit_angle_q16 = (int32_t)attack_angle;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "non-impact tick advances without damage");
    CHECK(state.hull == 1000U, "the warning interval is not itself a hit");

    state.tick_index = 35U;
    state.orbit_angle_q16 = (int32_t)attack_angle;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "scheduled counterattack resolves");
    CHECK(state.hull == 935U && state.last_hit_tick == 36U,
          "unshielded player is damaged only on the scheduled strike tick");

    CHECK(dak_fusion_state_init(&state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
          "shielded Warden attack state initialization");
    state.tick_index = 35U;
    state.orbit_speed_q16 = 0;
    state.orbit_angle_q16 = (int32_t)attack_angle;
    state.shield_ticks = 2U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "resonant shield covers scheduled strike");
    CHECK(state.hull == 1000U, "active resonant shield prevents strike damage");
    return 0;
}

static int test_six_seal_victory(void)
{
    const uint64_t seed = UINT64_C(0x1020304050607080);
    DakFusionState state;
    DakFusionInput input = {1U, 0U, 1U, 0U};

    CHECK(dak_fusion_state_init(&state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
          "six-seal encounter initialization");
    state.orbit_speed_q16 = 0;
    for (uint32_t strike = 1U; strike <= 6U; ++strike) {
        const uint64_t strike_tick = (uint64_t)strike * DAK_FUSION_BEAT_INTERVAL_TICKS;
        const uint32_t vulnerable_phase =
            (uint32_t)((strike_tick / 96U + (seed >> 5U)) & 1U);
        state.tick_index = strike_tick - 1U;
        state.orbit_angle_q16 = (int32_t)expected_boss_angle(seed, strike_tick);
        state.phase_layer = vulnerable_phase ^ 1U;
        CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
              "phase-locked seal strike advances");
        CHECK(state.boss_hp == 6U - strike,
              "each aligned beat and phase breaks exactly one seal");
    }
    CHECK(state.outcome == (uint32_t)DAK_FUSION_WON,
          "six broken seals complete the Rift Warden encounter");
    return 0;
}

static int test_rejects_invalid_input(void)
{
    DakFusionState state;
    DakFusionInput input = {0U, 0U, 2U, 0U};

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, UINT64_C(7)) == DAK_FUSION_OK,
        "invalid-input state initialization");
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_INVALID_ARGUMENT,
          "multi-tick simulation input rejected");
    input.dt_ticks = 1U;
    input.pressed = 2U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_INVALID_ARGUMENT,
          "unknown action bits rejected");
    input.pressed = 0U;
    input.reserved = 1U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_INVALID_ARGUMENT,
          "non-zero reserved bits rejected");

    input.reserved = 0U;
    state.abi_version++;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_ABI_MISMATCH,
          "ABI mismatch rejected");
    return 0;
}

int main(void)
{
    CHECK(sizeof(DakFusionInput) == 16U, "stable input structure layout");
    CHECK(sizeof(DakFusionState) == 136U, "stable fusion state ABI layout");
    CHECK(run_determinism_case(DAK_FUSION_AETHER_RELAY) == 0,
          "Aether Relay deterministic regression");
    CHECK(run_determinism_case(DAK_FUSION_RIFT_WARDEN) == 0,
          "Rift Warden deterministic regression");
    CHECK(test_integrated_controls() == 0, "cross-coupled controls regression");
    CHECK(test_boss_phase_lock() == 0, "phase-locked boss combat regression");
    CHECK(test_warden_attack_telegraph_contract() == 0, "Warden attack telegraph regression");
    CHECK(test_six_seal_victory() == 0, "six-seal encounter progression regression");
    CHECK(test_rejects_invalid_input() == 0, "input-boundary regression");

    puts("DAK fused game core passed: determinism, integrated controls, six-seal combat and attack timing.");
    return 0;
}
