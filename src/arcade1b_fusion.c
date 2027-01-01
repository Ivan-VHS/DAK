#include "dak/arcade1b/fusion.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

#define FUSION_HULL_MAX 1000U
#define FUSION_HEAT_MAX 1000U
#define FUSION_CHARGE_MAX 1000U
#define FUSION_BOSS_HP 6U
#define FUSION_BEAT_TICKS 48U
#define FUSION_BEAT_WINDOW 3U
#define FUSION_MIN_RADIUS 30000
#define FUSION_MAX_RADIUS 62000
#define FUSION_BASE_RADIUS 47000
#define FUSION_MAX_SPEED 4096
#define FUSION_ACTION_MASK 1U
#define FUSION_BOSS_TELEGRAPH_TICKS 24U
#define FUSION_BOSS_ATTACK_FLASH_TICKS 10U
#define FUSION_BOSS_VULNERABILITY_TICKS 60U
#define FUSION_BOSS_ANGLE_WINDOW 2600U

static int state_valid(const DakFusionState *state)
{
    return state != NULL &&
        state->struct_size == (uint32_t)sizeof(*state) &&
        state->abi_version == DAK_FUSION_ABI_VERSION &&
        (state->game_kind == (uint32_t)DAK_FUSION_AETHER_RELAY ||
         state->game_kind == (uint32_t)DAK_FUSION_RIFT_WARDEN) &&
        state->outcome <= (uint32_t)DAK_FUSION_LOST &&
        state->hull <= FUSION_HULL_MAX &&
        state->heat <= FUSION_HEAT_MAX &&
        state->charge <= FUSION_CHARGE_MAX &&
        state->was_held <= 1U &&
        state->phase_layer <= 1U &&
        state->ghost_ticks <= 12U &&
        state->shield_ticks <= 32U &&
        state->pulse_chain <= DAK_FUSION_MAX_PULSE_CHAIN &&
        state->cargo_collected <= 3U &&
        state->cargo_carried <= 3U &&
        state->cargo_delivered <= 3U &&
        state->boss_hp <= FUSION_BOSS_HP &&
        state->boss_phase <= 1U &&
        state->boss_stage <= (uint32_t)DAK_FUSION_BOSS_STAGE_PHASE_HUNT &&
        state->boss_attack_kind <= (uint32_t)DAK_FUSION_BOSS_ATTACK_PHASE_HUNT &&
        state->boss_telegraph_ticks <= FUSION_BOSS_TELEGRAPH_TICKS &&
        state->boss_attack_active_ticks <= FUSION_BOSS_ATTACK_FLASH_TICKS &&
        state->boss_vulnerable_ticks <= FUSION_BOSS_VULNERABILITY_TICKS &&
        state->boss_attack_angle_q16 < DAK_FUSION_FULL_TURN &&
        (state->game_kind != (uint32_t)DAK_FUSION_RIFT_WARDEN ||
         state->boss_attack_kind == state->boss_stage + 1U) &&
        (state->game_kind != (uint32_t)DAK_FUSION_AETHER_RELAY ||
         (state->boss_stage == 0U && state->boss_attack_kind == 0U &&
          state->boss_telegraph_ticks == 0U &&
          state->boss_attack_active_ticks == 0U &&
          state->boss_vulnerable_ticks == 0U &&
          state->boss_attack_angle_q16 == 0U)) &&
        state->reserved == 0U &&
        state->orbit_angle_q16 >= 0 &&
        (uint32_t)state->orbit_angle_q16 < DAK_FUSION_FULL_TURN &&
        state->orbit_radius_q16 >= FUSION_MIN_RADIUS &&
        state->orbit_radius_q16 <= FUSION_MAX_RADIUS &&
        state->orbit_speed_q16 >= -FUSION_MAX_SPEED &&
        state->orbit_speed_q16 <= FUSION_MAX_SPEED &&
        state->last_hit_tick <= state->tick_index;
}

static uint32_t clamp_u32(uint32_t value, uint32_t maximum)
{
    return value > maximum ? maximum : value;
}

static int32_t clamp_i32(int64_t value, int32_t minimum, int32_t maximum)
{
    if (value < (int64_t)minimum) return minimum;
    if (value > (int64_t)maximum) return maximum;
    return (int32_t)value;
}

static uint32_t wrap_angle(int64_t angle)
{
    int64_t wrapped = angle % (int64_t)DAK_FUSION_FULL_TURN;
    if (wrapped < 0) wrapped += (int64_t)DAK_FUSION_FULL_TURN;
    return (uint32_t)wrapped;
}

static uint32_t angular_distance(uint32_t left, uint32_t right)
{
    const uint32_t direct = left > right ? left - right : right - left;
    const uint32_t around = DAK_FUSION_FULL_TURN - direct;
    return direct < around ? direct : around;
}

static int on_beat(uint64_t tick)
{
    const uint32_t phase = (uint32_t)(tick % FUSION_BEAT_TICKS);
    return phase <= FUSION_BEAT_WINDOW ||
           phase >= FUSION_BEAT_TICKS - FUSION_BEAT_WINDOW;
}

static uint32_t seeded_angle(uint64_t seed, uint64_t tick, uint32_t rate,
                             uint32_t salt)
{
    const uint32_t seed_part = (uint32_t)(seed >> salt);
    const uint32_t tick_part = (uint32_t)(
        (tick % DAK_FUSION_FULL_TURN) * (uint64_t)(rate % DAK_FUSION_FULL_TURN));
    return (seed_part + tick_part) % DAK_FUSION_FULL_TURN;
}

static uint32_t rift_boss_stage(uint32_t boss_hp)
{
    if (boss_hp > 4U) return (uint32_t)DAK_FUSION_BOSS_STAGE_GRAVITY;
    if (boss_hp > 2U) return (uint32_t)DAK_FUSION_BOSS_STAGE_RUPTURE;
    return (uint32_t)DAK_FUSION_BOSS_STAGE_PHASE_HUNT;
}

static uint32_t rift_boss_period(uint32_t stage)
{
    static const uint32_t periods[] = {144U, 120U, 96U};
    return periods[stage <= 2U ? stage : 2U];
}

static uint32_t rift_boss_attack_angle(
    const DakFusionState *state,
    uint32_t stage,
    uint64_t strike_tick)
{
    static const uint32_t rates[] = {127U, 151U, 179U};
    static const uint32_t salts[] = {23U, 29U, 37U};
    const uint32_t period = rift_boss_period(stage);
    const uint64_t serial = strike_tick / period;
    const uint64_t stage_salt = (uint64_t)stage << 48U;
    const uint64_t strike_salt = serial * UINT64_C(0x9E3779B97F4A7C15);
    const uint64_t pattern_seed = state->seed ^ UINT64_C(0xF1E1D5) ^
        stage_salt ^ strike_salt;
    return seeded_angle(pattern_seed, strike_tick, rates[stage], salts[stage]);
}

static uint64_t rift_next_strike_tick(uint64_t tick, uint32_t period)
{
    const uint64_t remainder = tick % period;
    const uint64_t delta = (remainder == 0U && tick > 0U)
        ? 0U : (uint64_t)period - remainder;
    return UINT64_MAX - tick < delta ? UINT64_MAX : tick + delta;
}

static void add_score(DakFusionState *state, uint64_t points)
{
    if (UINT64_MAX - state->score < points) state->score = UINT64_MAX;
    else state->score += points;
}

static void apply_damage(DakFusionState *state, uint32_t damage)
{
    if (damage >= state->hull) state->hull = 0U;
    else state->hull -= damage;
    state->last_hit_tick = state->tick_index;
    state->combo = 0U;
    if (state->hull == 0U) state->outcome = (uint32_t)DAK_FUSION_LOST;
}

static void update_orbit(DakFusionState *state)
{
    state->orbit_angle_q16 = (int32_t)wrap_angle(
        (int64_t)state->orbit_angle_q16 + state->orbit_speed_q16);

    if (state->orbit_speed_q16 > 0) {
        state->orbit_speed_q16 -= state->orbit_speed_q16 / 192;
        if (state->orbit_speed_q16 == 0) state->orbit_speed_q16 = 1;
    } else if (state->orbit_speed_q16 < 0) {
        state->orbit_speed_q16 -= state->orbit_speed_q16 / 192;
        if (state->orbit_speed_q16 == 0) state->orbit_speed_q16 = -1;
    }

    if (state->orbit_radius_q16 < FUSION_BASE_RADIUS) {
        state->orbit_radius_q16 += 18;
    } else if (state->orbit_radius_q16 > FUSION_BASE_RADIUS) {
        state->orbit_radius_q16 -= 18;
    }
    state->orbit_radius_q16 = clamp_i32(
        state->orbit_radius_q16, FUSION_MIN_RADIUS, FUSION_MAX_RADIUS);
}

static void process_action(DakFusionState *state)
{
    const int beat = on_beat(state->tick_index);
    if (beat) {
        if (state->pulse_chain < DAK_FUSION_MAX_PULSE_CHAIN) {
            ++state->pulse_chain;
        }
        if (state->combo < UINT32_MAX) ++state->combo;
        state->phase_layer ^= 1U;
        state->shield_ticks = clamp_u32(state->shield_ticks + 3U, 32U);
        state->orbit_speed_q16 = clamp_i32(
            (int64_t)state->orbit_speed_q16 + 105 +
                (int64_t)state->pulse_chain * 22,
            -FUSION_MAX_SPEED, FUSION_MAX_SPEED);
        add_score(state, 60U * (uint64_t)state->pulse_chain);
    } else {
        state->pulse_chain = 0U;
        if (state->pulse_misses < UINT32_MAX) ++state->pulse_misses;
        state->combo = 0U;
        state->heat = clamp_u32(state->heat + 28U, FUSION_HEAT_MAX);
    }

    if (state->game_kind == (uint32_t)DAK_FUSION_RIFT_WARDEN &&
        beat && state->boss_vulnerable_ticks > 0U &&
        state->phase_layer == state->boss_phase && state->boss_hp > 0U) {
        const uint32_t boss_angle = seeded_angle(
            state->seed ^ UINT64_C(0xA11CE5EED),
            state->tick_index, 71U, 19U);
        if (angular_distance((uint32_t)state->orbit_angle_q16,
                             boss_angle) <= FUSION_BOSS_ANGLE_WINDOW) {
            --state->boss_hp;
            state->boss_vulnerable_ticks = 0U;
            add_score(state, 600U + 150U * (uint64_t)state->pulse_chain +
                       100U * (uint64_t)state->boss_stage);
            state->shield_ticks = clamp_u32(state->shield_ticks + 8U, 32U);
            if (state->boss_hp == 0U) {
                state->outcome = (uint32_t)DAK_FUSION_WON;
            }
        }
    }
}

static void update_hold(DakFusionState *state, uint32_t held)
{
    if (held != 0U) {
        if (state->hold_ticks < UINT32_MAX) ++state->hold_ticks;
        state->charge = clamp_u32(state->charge + 17U, FUSION_CHARGE_MAX);
        state->heat = clamp_u32(state->heat + 2U, FUSION_HEAT_MAX);

        if (state->hold_ticks >= 20U && state->ghost_cooldown == 0U) {
            state->phase_layer ^= 1U;
            state->ghost_ticks = 10U;
            state->ghost_cooldown = 48U;
            state->heat = clamp_u32(state->heat + 55U, FUSION_HEAT_MAX);
        }
    } else {
        if (state->was_held != 0U) {
            const int64_t impulse = 95 + (int64_t)state->charge * 3 +
                (int64_t)state->pulse_chain * 115;
            state->orbit_speed_q16 = clamp_i32(
                (int64_t)state->orbit_speed_q16 + impulse,
                -FUSION_MAX_SPEED, FUSION_MAX_SPEED);
            state->orbit_radius_q16 = clamp_i32(
                (int64_t)state->orbit_radius_q16 -
                    (int64_t)state->charge * 13,
                FUSION_MIN_RADIUS, FUSION_MAX_RADIUS);
            state->heat = clamp_u32(
                state->heat + state->charge / 12U, FUSION_HEAT_MAX);
            state->charge = 0U;
            state->hold_ticks = 0U;
        }
    }
    state->was_held = held;
}

static void update_common_timers(DakFusionState *state)
{
    if (state->ghost_ticks > 0U) --state->ghost_ticks;
    if (state->ghost_cooldown > 0U) --state->ghost_cooldown;
    if (state->shield_ticks > 0U) --state->shield_ticks;

    if (state->heat >= FUSION_HEAT_MAX) {
        state->heat = 780U;
        apply_damage(state, 90U);
        state->orbit_speed_q16 /= 2;
        state->pulse_chain = 0U;
    } else if (state->heat > 0U && state->tick_index % 4U == 0U) {
        --state->heat;
    }
}

static void update_aether_relay(DakFusionState *state)
{
    const uint32_t angle = (uint32_t)state->orbit_angle_q16;
    const uint32_t cargo_angle = seeded_angle(
        state->seed ^ ((uint64_t)state->cargo_collected * UINT64_C(0x9E3779B9)),
        state->tick_index, 97U, 11U);
    const uint32_t gate_angle = seeded_angle(
        state->seed ^ UINT64_C(0x51A7E),
        state->tick_index, 59U, 29U);
    const uint32_t hazard_angle = seeded_angle(
        state->seed ^ UINT64_C(0xBADC0FFEE),
        state->tick_index, 173U, 37U);
    const uint32_t cargo_phase =
        (uint32_t)((state->tick_index / 120U + state->cargo_collected) & 1U);
    const uint32_t gate_phase =
        (uint32_t)((state->tick_index / 84U + (state->seed >> 7U)) & 1U);
    const int cargo_lane =
        state->orbit_radius_q16 >= 39000 && state->orbit_radius_q16 <= 53500;

    if (state->cargo_collected < 3U && state->cargo_carried < 3U &&
        cargo_lane && state->phase_layer == cargo_phase &&
        angular_distance(angle, cargo_angle) <= 1900U) {
        ++state->cargo_collected;
        ++state->cargo_carried;
        add_score(state, 250U + 30U * (uint64_t)state->pulse_chain);
        if (state->combo < UINT32_MAX) ++state->combo;
    }

    if (state->cargo_carried > 0U &&
        angular_distance(angle, gate_angle) <= 2100U &&
        state->phase_layer == gate_phase && state->pulse_chain >= 2U) {
        --state->cargo_carried;
        ++state->cargo_delivered;
        state->pulse_chain = 0U;
        add_score(state, 700U);
        if (state->cargo_delivered >= 3U) {
            state->outcome = (uint32_t)DAK_FUSION_WON;
        }
    }

    if (state->shield_ticks == 0U && state->ghost_ticks == 0U &&
        state->tick_index - state->last_hit_tick >= 28U &&
        state->orbit_radius_q16 >= 50000 &&
        angular_distance(angle, hazard_angle) <= 1450U) {
        apply_damage(state, 75U);
    }

    if (state->tick_index > 0U && state->tick_index % 720U == 0U) {
        if (state->sector < UINT32_MAX) ++state->sector;
        state->orbit_speed_q16 = clamp_i32(
            (int64_t)state->orbit_speed_q16 + 90,
            -FUSION_MAX_SPEED, FUSION_MAX_SPEED);
    }
}

static void update_rift_warden(DakFusionState *state)
{
    const uint32_t angle = (uint32_t)state->orbit_angle_q16;
    const uint32_t next_stage = rift_boss_stage(state->boss_hp);
    const int stage_changed = next_stage != state->boss_stage;
    const uint32_t period = rift_boss_period(next_stage);
    const uint64_t strike_tick = rift_next_strike_tick(state->tick_index, period);
    const uint64_t ticks_until_strike = strike_tick - state->tick_index;

    state->boss_stage = next_stage;
    state->boss_attack_kind = next_stage + 1U;
    state->boss_attack_angle_q16 = rift_boss_attack_angle(
        state, next_stage, strike_tick);
    state->boss_telegraph_ticks =
        (ticks_until_strike > 0U &&
         ticks_until_strike <= FUSION_BOSS_TELEGRAPH_TICKS)
            ? (uint32_t)ticks_until_strike : 0U;

    if (state->boss_attack_active_ticks > 0U) {
        --state->boss_attack_active_ticks;
    }
    if (state->boss_vulnerable_ticks > 0U) {
        --state->boss_vulnerable_ticks;
    }

    /* A stage transition starts a fresh warning cycle; it never surprises the player. */
    if (!stage_changed && state->tick_index > 0U &&
        state->tick_index % period == 0U) {
        uint32_t damage = 70U;
        int attack_lands = 0;

        state->boss_attack_active_ticks = FUSION_BOSS_ATTACK_FLASH_TICKS;
        state->boss_vulnerable_ticks = 0U;

        if (next_stage == (uint32_t)DAK_FUSION_BOSS_STAGE_GRAVITY) {
            /* Gravitic Sweep cuts the outside lane: compress the orbit inward. */
            attack_lands = state->orbit_radius_q16 >= 50000 &&
                angular_distance(angle, state->boss_attack_angle_q16) <= 2300U;
        } else if (next_stage == (uint32_t)DAK_FUSION_BOSS_STAGE_RUPTURE) {
            /* Rift Core Rupture catches the inside lane: ride the outer orbit. */
            damage = 82U;
            attack_lands = state->orbit_radius_q16 <= 40000 &&
                angular_distance(angle, state->boss_attack_angle_q16) <= 2300U;
        } else {
            /* Phase Hunt follows the matching layer; slipping phases avoids it. */
            damage = 95U;
            attack_lands = state->phase_layer == state->boss_phase &&
                angular_distance(angle, state->boss_attack_angle_q16) <= 2300U;
        }

        if (attack_lands && state->shield_ticks == 0U &&
            state->ghost_ticks == 0U &&
            state->tick_index - state->last_hit_tick >= 18U) {
            apply_damage(state, damage);
        } else {
            /* Only a clean lane/phase dodge or a live defensive effect opens a counter. */
            state->boss_vulnerable_ticks = FUSION_BOSS_VULNERABILITY_TICKS;
        }
    }

    if (state->boss_hp == 0U) {
        state->outcome = (uint32_t)DAK_FUSION_WON;
        state->boss_vulnerable_ticks = 0U;
    }
}

const char *dak_fusion_result_name(DakFusionResult result)
{
    switch (result) {
        case DAK_FUSION_OK: return "ok";
        case DAK_FUSION_INVALID_ARGUMENT: return "invalid argument";
        case DAK_FUSION_ABI_MISMATCH: return "ABI mismatch";
        case DAK_FUSION_GAME_OVER: return "game over";
        case DAK_FUSION_NUMERIC_OVERFLOW: return "numeric overflow";
        default: return "unknown result";
    }
}

DakFusionResult dak_fusion_state_init(
    DakFusionState *state,
    DakFusionGameKind game_kind,
    uint64_t seed)
{
    if (state == NULL) return DAK_FUSION_INVALID_ARGUMENT;
    if (game_kind != DAK_FUSION_AETHER_RELAY &&
        game_kind != DAK_FUSION_RIFT_WARDEN) {
        return DAK_FUSION_INVALID_ARGUMENT;
    }

    memset(state, 0, sizeof(*state));
    state->struct_size = (uint32_t)sizeof(*state);
    state->abi_version = DAK_FUSION_ABI_VERSION;
    state->game_kind = (uint32_t)game_kind;
    state->outcome = (uint32_t)DAK_FUSION_RUNNING;
    state->seed = seed == 0U ? UINT64_C(0xDA4F0510) : seed;
    state->hull = FUSION_HULL_MAX;
    state->boss_hp = FUSION_BOSS_HP;
    state->orbit_angle_q16 = (int32_t)wrap_angle((int64_t)(uint32_t)state->seed);
    state->orbit_speed_q16 = 145;
    state->orbit_radius_q16 = FUSION_BASE_RADIUS;
    state->boss_phase = (uint32_t)((state->seed >> 5U) & 1U);
    if (game_kind == DAK_FUSION_RIFT_WARDEN) {
        state->boss_stage = (uint32_t)DAK_FUSION_BOSS_STAGE_GRAVITY;
        state->boss_attack_kind = (uint32_t)DAK_FUSION_BOSS_ATTACK_OUTER_SWEEP;
        state->boss_attack_angle_q16 = rift_boss_attack_angle(
            state, state->boss_stage, rift_boss_period(state->boss_stage));
    }
    return DAK_FUSION_OK;
}

DakFusionResult dak_fusion_step(
    DakFusionState *state,
    const DakFusionInput *input)
{
    uint32_t held;
    if (!state_valid(state)) return DAK_FUSION_ABI_MISMATCH;
    if (input == NULL || input->dt_ticks != 1U ||
        input->reserved != 0U ||
        (input->pressed & ~FUSION_ACTION_MASK) != 0U ||
        (input->held & ~FUSION_ACTION_MASK) != 0U) {
        return DAK_FUSION_INVALID_ARGUMENT;
    }
    if (state->outcome != (uint32_t)DAK_FUSION_RUNNING) {
        return DAK_FUSION_GAME_OVER;
    }
    if (state->tick_index == UINT64_MAX) {
        return DAK_FUSION_NUMERIC_OVERFLOW;
    }

    ++state->tick_index;
    held = input->held;

    if (state->game_kind == (uint32_t)DAK_FUSION_RIFT_WARDEN) {
        state->boss_phase =
            (uint32_t)((state->tick_index / 96U + (state->seed >> 5U)) & 1U);
    }
    if (input->pressed != 0U) process_action(state);
    if (state->outcome == (uint32_t)DAK_FUSION_RUNNING) {
        update_hold(state, held);
        update_orbit(state);
        update_common_timers(state);

        if (state->outcome == (uint32_t)DAK_FUSION_RUNNING) {
            if (state->game_kind == (uint32_t)DAK_FUSION_AETHER_RELAY) {
                update_aether_relay(state);
            } else {
                update_rift_warden(state);
            }
        }
    }

    return state_valid(state) ? DAK_FUSION_OK : DAK_FUSION_ABI_MISMATCH;
}

static uint64_t hash_mix(uint64_t hash, uint64_t value)
{
    unsigned int index;
    for (index = 0U; index < 8U; ++index) {
        hash ^= (uint8_t)(value & UINT64_C(0xFF));
        hash *= UINT64_C(1099511628211);
        value >>= 8U;
    }
    return hash;
}

DakFusionResult dak_fusion_state_digest(
    const DakFusionState *state,
    uint64_t *digest_out)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    if (!state_valid(state) || digest_out == NULL) {
        return DAK_FUSION_INVALID_ARGUMENT;
    }

    hash = hash_mix(hash, state->struct_size);
    hash = hash_mix(hash, state->abi_version);
    hash = hash_mix(hash, state->game_kind);
    hash = hash_mix(hash, state->outcome);
    hash = hash_mix(hash, state->seed);
    hash = hash_mix(hash, state->tick_index);
    hash = hash_mix(hash, state->score);
    hash = hash_mix(hash, state->hull);
    hash = hash_mix(hash, state->heat);
    hash = hash_mix(hash, state->charge);
    hash = hash_mix(hash, state->hold_ticks);
    hash = hash_mix(hash, state->was_held);
    hash = hash_mix(hash, state->phase_layer);
    hash = hash_mix(hash, state->ghost_ticks);
    hash = hash_mix(hash, state->ghost_cooldown);
    hash = hash_mix(hash, state->shield_ticks);
    hash = hash_mix(hash, state->pulse_chain);
    hash = hash_mix(hash, state->pulse_misses);
    hash = hash_mix(hash, state->combo);
    hash = hash_mix(hash, state->cargo_collected);
    hash = hash_mix(hash, state->cargo_carried);
    hash = hash_mix(hash, state->cargo_delivered);
    hash = hash_mix(hash, state->boss_hp);
    hash = hash_mix(hash, state->boss_phase);
    hash = hash_mix(hash, state->sector);
    hash = hash_mix(hash, (uint32_t)state->orbit_angle_q16);
    hash = hash_mix(hash, (uint32_t)state->orbit_speed_q16);
    hash = hash_mix(hash, (uint32_t)state->orbit_radius_q16);
    hash = hash_mix(hash, state->last_hit_tick);
    hash = hash_mix(hash, state->boss_stage);
    hash = hash_mix(hash, state->boss_attack_kind);
    hash = hash_mix(hash, state->boss_telegraph_ticks);
    hash = hash_mix(hash, state->boss_attack_active_ticks);
    hash = hash_mix(hash, state->boss_vulnerable_ticks);
    hash = hash_mix(hash, state->boss_attack_angle_q16);
    *digest_out = hash;
    return DAK_FUSION_OK;
}
