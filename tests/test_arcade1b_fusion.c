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
    CHECK(test_rejects_invalid_input() == 0, "input-boundary regression");

    puts("DAK fused game core passed: determinism, integrated controls and input bounds.");
    return 0;
}
