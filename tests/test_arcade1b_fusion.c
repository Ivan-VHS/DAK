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

static uint32_t expected_boss_attack_angle(uint64_t seed,
                                                uint64_t strike_tick,
                                                uint32_t stage)
{
    static const uint32_t periods[] = {144U, 120U, 96U};
    static const uint32_t rates[] = {127U, 151U, 179U};
    static const uint32_t salts[] = {23U, 29U, 37U};
    const uint64_t serial = strike_tick / periods[stage];
    const uint64_t pattern_seed = seed ^ UINT64_C(0xF1E1D5) ^
        ((uint64_t)stage << 48U) ^
        (serial * UINT64_C(0x9E3779B97F4A7C15));
    const uint32_t seed_part = (uint32_t)(pattern_seed >> salts[stage]);
    const uint32_t tick_part = (uint32_t)(
        (strike_tick % DAK_FUSION_FULL_TURN) * (uint64_t)rates[stage]);
    return (seed_part + tick_part) % DAK_FUSION_FULL_TURN;
}

static int test_boss_telegraph_and_lane_attacks(void)
{
    const uint64_t seed = UINT64_C(0xA11CE);
    DakFusionState state;
    DakFusionInput input = {0U, 0U, 1U, 0U};
    uint32_t target;

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "boss telegraph state initialization");
    state.tick_index = 119U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "first attack enters warning window");
    CHECK(state.boss_attack_kind == DAK_FUSION_BOSS_ATTACK_OUTER_SWEEP,
          "first boss stage is the outer sweep");
    CHECK(state.boss_telegraph_ticks == 24U,
          "outer sweep is telegraphed 24 ticks before impact");
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "warning countdown advances deterministically");
    CHECK(state.boss_telegraph_ticks == 23U,
          "telegraph countdown loses exactly one simulation tick");

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "outer sweep hit-test initialization");
    state.tick_index = 143U;
    state.orbit_radius_q16 = 52000;
    target = expected_boss_attack_angle(seed, 144U, 0U);
    state.orbit_angle_q16 = (int32_t)((target + DAK_FUSION_FULL_TURN - 145U) %
                                      DAK_FUSION_FULL_TURN);
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "outer sweep impact resolves");
    CHECK(state.hull == 930U,
          "outer sweep hits a player exposed on the outer lane");
    CHECK(state.boss_attack_active_ticks == 10U,
          "attack impact is represented in simulation state");
    CHECK(state.boss_vulnerable_ticks == 0U,
          "taking the outer sweep does not grant a counter window");

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "outer lane dodge initialization");
    state.tick_index = 143U;
    state.orbit_radius_q16 = 38000;
    target = expected_boss_attack_angle(seed, 144U, 0U);
    state.orbit_angle_q16 = (int32_t)((target + DAK_FUSION_FULL_TURN - 145U) %
                                      DAK_FUSION_FULL_TURN);
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "inward dodge resolves");
    CHECK(state.hull == 1000U,
          "compressing the orbit avoids the outer sweep");
    CHECK(state.boss_vulnerable_ticks == 60U,
          "a clean lane dodge opens the counter window");

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "shield defence initialization");
    state.tick_index = 143U;
    state.orbit_radius_q16 = 52000;
    state.shield_ticks = 8U;
    target = expected_boss_attack_angle(seed, 144U, 0U);
    state.orbit_angle_q16 = (int32_t)((target + DAK_FUSION_FULL_TURN - 145U) %
                                      DAK_FUSION_FULL_TURN);
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "resonant shield defence resolves");
    CHECK(state.hull == 1000U && state.boss_vulnerable_ticks == 60U,
          "a live resonant shield blocks the strike and permits a counter");
    return 0;
}

static int test_boss_stage_escalation(void)
{
    const uint64_t seed = UINT64_C(0x515EED);
    DakFusionState state;
    DakFusionInput input = {0U, 0U, 1U, 0U};
    uint32_t target;

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "stage-two state initialization");
    state.boss_hp = 4U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "damage threshold advances Warden to stage two");
    CHECK(state.boss_stage == DAK_FUSION_BOSS_STAGE_RUPTURE &&
          state.boss_attack_kind == DAK_FUSION_BOSS_ATTACK_INNER_RUPTURE,
          "stage two selects the inner-lane rupture");
    state.tick_index = 119U;
    state.orbit_radius_q16 = 38000;
    target = expected_boss_attack_angle(seed, 120U, 1U);
    state.orbit_angle_q16 = (int32_t)((target + DAK_FUSION_FULL_TURN - 145U) %
                                      DAK_FUSION_FULL_TURN);
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "inner rupture impact resolves");
    CHECK(state.hull == 918U && state.boss_vulnerable_ticks == 0U,
          "taking the inner rupture does not open a counter window");

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "stage-three state initialization");
    state.boss_hp = 2U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "second damage threshold advances Warden to stage three");
    CHECK(state.boss_stage == DAK_FUSION_BOSS_STAGE_PHASE_HUNT &&
          state.boss_attack_kind == DAK_FUSION_BOSS_ATTACK_PHASE_HUNT,
          "stage three selects the phase hunt");
    state.tick_index = 95U;
    state.phase_layer = (uint32_t)((96U / 96U + (seed >> 5U)) & 1U);
    state.orbit_radius_q16 = 47000;
    target = expected_boss_attack_angle(seed, 96U, 2U);
    state.orbit_angle_q16 = (int32_t)((target + DAK_FUSION_FULL_TURN - 145U) %
                                      DAK_FUSION_FULL_TURN);
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "phase hunt impact resolves");
    CHECK(state.hull == 905U && state.boss_vulnerable_ticks == 0U,
          "phase hunt punishes the matching phase without opening a counter window");
    return 0;
}

static int test_boss_counter_window_and_phase_lock(void)
{
    const uint64_t seed = UINT64_C(1);
    DakFusionState state;
    DakFusionInput input = {1U, 0U, 1U, 0U};
    const uint32_t strike_angle = expected_boss_angle(seed, 192U);
    const uint32_t boss_phase = (uint32_t)((192U / 96U + (seed >> 5U)) & 1U);
    const int32_t aligned_orbit = (int32_t)(
        (strike_angle + DAK_FUSION_FULL_TURN - 145U) % DAK_FUSION_FULL_TURN);

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "counter-window state initialization");
    state.tick_index = 191U;
    state.boss_vulnerable_ticks = 30U;
    state.orbit_angle_q16 = aligned_orbit;
    state.phase_layer = boss_phase ^ 1U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "beat-perfect counter during exposed core window");
    CHECK(state.phase_layer == boss_phase,
          "beat pulse shifts the player into the Warden's current phase");
    CHECK(state.boss_hp == 5U,
          "beat, phase, angle and exposed-core window are all required");

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "closed-core state initialization");
    state.tick_index = 191U;
    state.orbit_angle_q16 = aligned_orbit;
    state.phase_layer = boss_phase ^ 1U;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "phase-locked pulse while Warden core is closed");
    CHECK(state.boss_hp == 6U,
          "correct phase and angle cannot damage a closed boss core");

    CHECK(dak_fusion_state_init(
        &state, DAK_FUSION_RIFT_WARDEN, seed) == DAK_FUSION_OK,
        "wrong-phase counter state initialization");
    state.tick_index = 191U;
    state.boss_vulnerable_ticks = 30U;
    state.orbit_angle_q16 = aligned_orbit;
    state.phase_layer = boss_phase;
    CHECK(dak_fusion_step(&state, &input) == DAK_FUSION_OK,
          "wrong-phase counter pulse");
    CHECK(state.boss_hp == 6U,
          "open core still rejects a pulse from the wrong phase");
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
    CHECK(sizeof(DakFusionState) == 160U, "stable fusion state ABI v2 layout");
    CHECK(run_determinism_case(DAK_FUSION_AETHER_RELAY) == 0,
          "Aether Relay deterministic regression");
    CHECK(run_determinism_case(DAK_FUSION_RIFT_WARDEN) == 0,
          "Rift Warden deterministic regression");
    CHECK(test_integrated_controls() == 0, "cross-coupled controls regression");
    CHECK(test_boss_telegraph_and_lane_attacks() == 0,
          "Rift Warden telegraph and lane-dodge regression");
    CHECK(test_boss_stage_escalation() == 0,
          "Rift Warden three-stage escalation regression");
    CHECK(test_boss_counter_window_and_phase_lock() == 0,
          "Rift Warden exposed-core counter regression");
    CHECK(test_rejects_invalid_input() == 0, "input-boundary regression");

    puts("DAK fused game core passed: determinism, boss telegraphs, three stages, counter windows and input bounds.");
    return 0;
}
