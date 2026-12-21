#include "dak/arcade1b/arcade1b.h"

#include <limits.h>
#include <string.h>

_Static_assert(sizeof(DakArcade1BFrameInput) == 16U, "FrameInput ABI size");
_Static_assert(sizeof(DakArcade1BLoopModifiers) == 16U, "LoopModifiers ABI size");
_Static_assert(sizeof(DakArcade1BGameStatus) == 36U, "GameStatus ABI size");
_Static_assert(sizeof(DakArcade1BProfile) == 52U, "Profile ABI size");
_Static_assert(sizeof(DakArcade1BState) == 228U, "State ABI size");
_Static_assert(sizeof(DakArcade1BSnapshot) == 244U, "Snapshot ABI size");
_Static_assert(offsetof(DakArcade1BState, status) == 32U, "State.status ABI offset");
_Static_assert(offsetof(DakArcade1BState, action_queue) == 112U, "State.action_queue ABI offset");
_Static_assert(offsetof(DakArcade1BState, profile) == 176U, "State.profile ABI offset");

#define Q16_ACCELERATION INT32_C(1024)
#define PENDULUM_BRAKE_NUMERATOR UINT64_C(220000000)
#define NS_PER_SECOND UINT64_C(1000000000)
#define UINT32_FLAG_MASK (DAK_ARCADE1B_INVERT_POLARITY | \
                          DAK_ARCADE1B_REVERSE_DIRECTION | \
                          DAK_ARCADE1B_BLIND_PULSE)
#define INPUT_FLAG_MASK (DAK_ARCADE1B_PRESS_ACTION | \
                         DAK_ARCADE1B_COMPLETE_LOOP | \
                         DAK_ARCADE1B_ON_BEAT | \
                         DAK_ARCADE1B_NEAR_OBSTACLE)
#define HELD_FLAG_MASK (DAK_ARCADE1B_HELD_ACTION | DAK_ARCADE1B_HELD_GHOST)

static int profile_valid(const DakArcade1BProfile *profile) {
    return profile != NULL &&
           profile->base_hp > 0U && profile->base_hp <= (uint32_t)INT32_MAX &&
           profile->opponent_hp > 0U && profile->opponent_hp <= (uint32_t)INT32_MAX &&
           profile->multiplier_q16 > 0U && profile->multiplier_q16 <= UINT32_C(16777216) &&
           profile->lifesteal_permille <= 1000U &&
           profile->light_damage_min > 0U &&
           profile->light_damage_min <= profile->light_damage_max &&
           profile->heavy_damage_min > 0U &&
           profile->heavy_damage_min <= profile->heavy_damage_max &&
           profile->light_damage_max <= 100000U &&
           profile->heavy_damage_max <= 100000U;
}

static int state_valid(const DakArcade1BState *state) {
    uint32_t i;
    if (state == NULL ||
        state->struct_size != (uint32_t)sizeof(*state) ||
        state->abi_major != DAK_ARCADE1B_ABI_MAJOR ||
        state->abi_minor > DAK_ARCADE1B_ABI_MINOR ||
        state->game_kind < (uint32_t)DAK_ARCADE1B_PENDULUM_LATCH ||
        state->game_kind > (uint32_t)DAK_ARCADE1B_PULSE_VAULT ||
        state->phase > (uint32_t)DAK_ARCADE1B_LOOP_B ||
        state->status.phase != (uint8_t)state->phase ||
        state->status.has_just_shield > 1U ||
        state->status.completed_loop > 1U ||
        state->status.game_over > 1U ||
        state->queue_count > DAK_ARCADE1B_ACTION_CAPACITY ||
        state->queue_cursor > state->queue_count ||
        state->phase_layer > 1U ||
        state->ghost_active > 1U ||
        state->pulse_latches > 4U ||
        state->pulse_master_lock > 1U ||
        state->pulse_seen_action > 1U ||
        state->guard_active > 1U ||
        state->reserved != 0U ||
        state->multiplier_q16 <= 0 ||
        !profile_valid(&state->profile)) {
        return 0;
    }
    if (state->status.player_hp < 0 ||
        state->status.player_hp > (int32_t)state->profile.base_hp ||
        state->status.opponent_hp < 0 ||
        state->status.opponent_hp > (int32_t)state->profile.opponent_hp ||
        state->pulse_last_action_tick > state->tick_index ||
        (state->pulse_seen_action == 0U && state->pulse_last_action_tick != 0U) ||
        (state->status.game_over == 0U &&
         (state->status.player_hp == 0 || state->status.opponent_hp == 0))) {
        return 0;
    }
    for (i = 0U; i < state->queue_count; ++i) {
        if (state->action_queue[i] < (uint32_t)DAK_ARCADE1B_PUNCH ||
            state->action_queue[i] > (uint32_t)DAK_ARCADE1B_BLOCK) return 0;
    }
    for (i = state->queue_count; i < DAK_ARCADE1B_ACTION_CAPACITY; ++i) {
        if (state->action_queue[i] != 0U) return 0;
    }
    return 1;
}

static uint32_t random_next(DakArcade1BState *state) {
    uint32_t value;
    state->rng_state = state->rng_state * UINT32_C(747796405) + UINT32_C(2891336453);
    value = state->rng_state;
    value = ((value >> ((value >> 28U) + 4U)) ^ value) * UINT32_C(277803737);
    return (value >> 22U) ^ value;
}

static uint32_t random_between(DakArcade1BState *state, uint32_t minimum,
                               uint32_t maximum) {
    const uint32_t range = maximum - minimum + 1U;
    return minimum + (random_next(state) % range);
}

static void score_add(DakArcade1BState *state, uint32_t base_points) {
    const uint64_t scaled = ((uint64_t)base_points *
                             (uint64_t)(uint32_t)state->multiplier_q16) >> 16U;
    if (UINT64_MAX - state->status.score < scaled) {
        state->status.score = UINT64_MAX;
    } else {
        state->status.score += scaled;
    }
}

static uint32_t scale_ticks(uint32_t ticks, int32_t scale_q16) {
    uint64_t scaled;
    if (ticks == 0U) return 0U;
    scaled = ((uint64_t)ticks * (uint64_t)(uint32_t)scale_q16) >> 16U;
    if (scaled == 0U) scaled = 1U;
    if (scaled > UINT32_MAX) return UINT32_MAX;
    return (uint32_t)scaled;
}

static void apply_damage(DakArcade1BState *state, uint32_t damage) {
    uint32_t healing;
    const int32_t actual = damage >= (uint32_t)state->status.opponent_hp
        ? state->status.opponent_hp : (int32_t)damage;
    state->status.opponent_hp -= actual;
    score_add(state, (uint32_t)actual);
    if (state->status.combo < UINT32_MAX) ++state->status.combo;
    healing = (uint32_t)(((uint64_t)(uint32_t)actual *
                          state->profile.lifesteal_permille) / 1000U);
    if (healing > 0U && state->status.player_hp < (int32_t)state->profile.base_hp) {
        const int32_t room = (int32_t)state->profile.base_hp - state->status.player_hp;
        state->status.player_hp += healing > (uint32_t)room ? room : (int32_t)healing;
    }
}

static void resolve_one_queued_action(DakArcade1BState *state) {
    uint32_t action;
    uint32_t damage;
    if (state->queue_cursor >= state->queue_count) return;
    action = state->action_queue[state->queue_cursor++];
    if (action == (uint32_t)DAK_ARCADE1B_BLOCK) {
        state->guard_active = 1U;
        state->status.combo = 0U;
        return;
    }
    state->guard_active = 0U;
    if (action == (uint32_t)DAK_ARCADE1B_PUNCH) {
        damage = random_between(state, state->profile.light_damage_min,
                                state->profile.light_damage_max);
    } else {
        damage = random_between(state, state->profile.heavy_damage_min,
                                state->profile.heavy_damage_max);
    }
    apply_damage(state, damage);
}

static int hold_exceeds_ticks(uint32_t hold_ticks, uint32_t threshold_ticks,
                              int32_t window_scale_q16) {
    if (threshold_ticks == 0U) return 0;
    return hold_ticks >= scale_ticks(threshold_ticks, window_scale_q16);
}

static void advance_phase(DakArcade1BState *state) {
    const int completed_full_loop =
        state->phase == (uint32_t)DAK_ARCADE1B_LOOP_B;
    state->status.completed_loop = 1U;
    if (state->phase == (uint32_t)DAK_ARCADE1B_LOOP_A) {
        state->phase = (uint32_t)DAK_ARCADE1B_FEVER;
    } else if (state->phase == (uint32_t)DAK_ARCADE1B_FEVER) {
        state->phase = (uint32_t)DAK_ARCADE1B_LOOP_B;
    } else {
        state->phase = (uint32_t)DAK_ARCADE1B_LOOP_A;
        if (state->status.loop_index < UINT32_MAX) ++state->status.loop_index;
    }
    state->status.phase = (uint8_t)state->phase;
    if (completed_full_loop != 0 &&
        state->profile.regen_per_loop > 0U &&
        state->status.player_hp < (int32_t)state->profile.base_hp) {
        const int32_t room = (int32_t)state->profile.base_hp - state->status.player_hp;
        const uint32_t healing = state->profile.regen_per_loop;
        state->status.player_hp += healing > (uint32_t)room ? room : (int32_t)healing;
    }
}

const char *dak_arcade1b_result_name(DakArcade1BResult result) {
    switch (result) {
        case DAK_ARCADE1B_OK: return "ok";
        case DAK_ARCADE1B_INVALID_ARGUMENT: return "invalid argument";
        case DAK_ARCADE1B_ABI_MISMATCH: return "ABI mismatch";
        case DAK_ARCADE1B_QUEUE_FULL: return "action queue full";
        case DAK_ARCADE1B_SNAPSHOT_CORRUPT: return "snapshot checksum or payload invalid";
        case DAK_ARCADE1B_GAME_OVER: return "game over";
        case DAK_ARCADE1B_NUMERIC_OVERFLOW: return "numeric overflow";
        default: return "unknown result";
    }
}

void dak_arcade1b_legacy_profile(DakArcade1BProfile *profile_out) {
    if (profile_out == NULL) return;
    memset(profile_out, 0, sizeof(*profile_out));
    profile_out->base_hp = 50U;
    profile_out->opponent_hp = 50U;
    profile_out->multiplier_q16 = (uint32_t)DAK_ARCADE1B_LEGACY_MULTIPLIER_Q16;
    profile_out->light_damage_min = 1U;
    profile_out->light_damage_max = 3U;
    profile_out->heavy_damage_min = 3U;
    profile_out->heavy_damage_max = 10U;
    /* Regen and life-steal are data-driven: load their historical rates into these fields. */
}

DakArcade1BResult dak_arcade1b_state_init(
    DakArcade1BState *state,
    DakArcade1BGameKind game_kind,
    uint64_t seed,
    const DakArcade1BProfile *profile
) {
    if (state == NULL || profile == NULL) return DAK_ARCADE1B_INVALID_ARGUMENT;
    if (!profile_valid(profile) ||
        game_kind < DAK_ARCADE1B_PENDULUM_LATCH ||
        game_kind > DAK_ARCADE1B_PULSE_VAULT) {
        return DAK_ARCADE1B_INVALID_ARGUMENT;
    }
    memset(state, 0, sizeof(*state));
    state->struct_size = (uint32_t)sizeof(*state);
    state->abi_major = DAK_ARCADE1B_ABI_MAJOR;
    state->abi_minor = DAK_ARCADE1B_ABI_MINOR;
    state->game_kind = (uint32_t)game_kind;
    state->phase = (uint32_t)DAK_ARCADE1B_LOOP_A;
    state->seed = seed;
    state->status.phase = (uint8_t)DAK_ARCADE1B_LOOP_A;
    state->status.player_hp = (int32_t)profile->base_hp;
    state->status.opponent_hp = (int32_t)profile->opponent_hp;
    state->pendulum_direction = 1;
    state->rng_state = (uint32_t)(seed ^ UINT64_C(0x9E3779B9));
    if (state->rng_state == 0U) state->rng_state = UINT32_C(0xA341316C);
    state->multiplier_q16 = (int32_t)profile->multiplier_q16;
    state->profile = *profile;
    return DAK_ARCADE1B_OK;
}

DakArcade1BResult dak_arcade1b_queue_action(
    DakArcade1BState *state, DakArcade1BAction action
) {
    if (!state_valid(state)) return DAK_ARCADE1B_ABI_MISMATCH;
    if (action < DAK_ARCADE1B_PUNCH || action > DAK_ARCADE1B_BLOCK) {
        return DAK_ARCADE1B_INVALID_ARGUMENT;
    }
    if (state->queue_count >= DAK_ARCADE1B_ACTION_CAPACITY) {
        return DAK_ARCADE1B_QUEUE_FULL;
    }
    state->action_queue[state->queue_count++] = (uint32_t)action;
    return DAK_ARCADE1B_OK;
}

DakArcade1BResult dak_arcade1b_queue_reset(DakArcade1BState *state) {
    if (!state_valid(state)) return DAK_ARCADE1B_ABI_MISMATCH;
    memset(state->action_queue, 0, sizeof(state->action_queue));
    state->queue_count = 0U;
    state->queue_cursor = 0U;
    return DAK_ARCADE1B_OK;
}

DakArcade1BResult dak_arcade1b_step(
    DakArcade1BState *state,
    const DakArcade1BFrameInput *input,
    const DakArcade1BLoopModifiers *modifiers
) {
    uint32_t action_pressed;
    const int lockout_was_active = state != NULL && state->status.lockout_remaining > 0U;
    if (!state_valid(state) || input == NULL || modifiers == NULL) {
        return DAK_ARCADE1B_INVALID_ARGUMENT;
    }
    if (input->dt_ticks != 1U || input->hold_duration_ticks > 360000U ||
        (input->pressed_this_frame & ~INPUT_FLAG_MASK) != 0U ||
        (input->held & ~HELD_FLAG_MASK) != 0U ||
        modifiers->speed_scale_q16 <= 0 || modifiers->window_scale_q16 <= 0 ||
        (modifiers->flags & ~UINT32_FLAG_MASK) != 0U || modifiers->reserved != 0U) {
        return DAK_ARCADE1B_INVALID_ARGUMENT;
    }
    if (state->status.game_over != 0U) return DAK_ARCADE1B_GAME_OVER;
    if (state->tick_index == UINT64_MAX) return DAK_ARCADE1B_NUMERIC_OVERFLOW;
    if (state->game_kind == (uint32_t)DAK_ARCADE1B_PENDULUM_LATCH &&
        (input->held & DAK_ARCADE1B_HELD_ACTION) != 0U &&
        ((uint64_t)input->hold_duration_ticks * NS_PER_SECOND <=
         PENDULUM_BRAKE_NUMERATOR * (uint64_t)DAK_ARCADE1B_TICK_HZ)) {
        const int64_t acceleration =
            ((int64_t)Q16_ACCELERATION * modifiers->speed_scale_q16) >> 16U;
        if ((int64_t)state->pendulum_speed_q16 + acceleration > INT32_MAX) {
            return DAK_ARCADE1B_NUMERIC_OVERFLOW;
        }
    }

    ++state->tick_index;
    state->status.completed_loop = 0U;
    state->status.has_just_shield = 0U;
    if (state->status.lockout_remaining > 0U) --state->status.lockout_remaining;
    action_pressed = input->pressed_this_frame & DAK_ARCADE1B_PRESS_ACTION;

    if (state->game_kind == (uint32_t)DAK_ARCADE1B_PENDULUM_LATCH) {
        if ((input->held & DAK_ARCADE1B_HELD_ACTION) != 0U) {
            const uint64_t held_ns_scaled = (uint64_t)input->hold_duration_ticks *
                                            NS_PER_SECOND;
            const uint64_t brake_ns_scaled = PENDULUM_BRAKE_NUMERATOR *
                                             (uint64_t)DAK_ARCADE1B_TICK_HZ;
            if (held_ns_scaled > brake_ns_scaled) {
                state->pendulum_speed_q16 = 0;
            } else {
                const int64_t acceleration =
                    ((int64_t)Q16_ACCELERATION * modifiers->speed_scale_q16) >> 16U;
                const int64_t next_speed = (int64_t)state->pendulum_speed_q16 + acceleration;
                state->pendulum_speed_q16 = (int32_t)next_speed;
                state->pendulum_held_ticks = input->hold_duration_ticks;
            }
        }
        if (action_pressed != 0U) {
            int32_t direction = (state->phase == (uint32_t)DAK_ARCADE1B_LOOP_B) ? -1 : 1;
            if ((modifiers->flags & DAK_ARCADE1B_REVERSE_DIRECTION) != 0U) direction = -direction;
            if ((modifiers->flags & DAK_ARCADE1B_INVERT_POLARITY) != 0U) direction = -direction;
            state->pendulum_direction = direction;
            if ((input->pressed_this_frame & DAK_ARCADE1B_ON_BEAT) != 0U) {
                state->status.has_just_shield = 1U;
                if (state->status.combo <= UINT32_MAX - 2U) state->status.combo += 2U;
                if (UINT32_MAX - state->status.fuel_or_timer < state->profile.fuel_refill_units) {
                    state->status.fuel_or_timer = UINT32_MAX;
                } else {
                    state->status.fuel_or_timer += state->profile.fuel_refill_units;
                }
                if (state->multiplier_q16 <= INT32_MAX - 2 * DAK_ARCADE1B_Q16_ONE) {
                    state->multiplier_q16 += 2 * DAK_ARCADE1B_Q16_ONE;
                } else {
                    state->multiplier_q16 = INT32_MAX;
                }
                score_add(state, 10U);
            } else {
                state->status.combo = 0U;
            }
        }
    } else if (state->game_kind == (uint32_t)DAK_ARCADE1B_PHASE_SHIFT) {
        if (action_pressed != 0U) {
            uint32_t next_layer = state->phase_layer ^ 1U;
            if ((modifiers->flags & DAK_ARCADE1B_INVERT_POLARITY) != 0U) next_layer ^= 1U;
            state->phase_layer = next_layer;
            if ((input->pressed_this_frame & DAK_ARCADE1B_NEAR_OBSTACLE) != 0U) {
                state->status.has_just_shield = 1U;
                if (state->status.combo < UINT32_MAX) ++state->status.combo;
                score_add(state, 5U);
            }
        }
        if ((input->held & DAK_ARCADE1B_HELD_GHOST) != 0U) {
            state->ghost_active = 1U;
            if (state->ghost_meter < UINT32_MAX) ++state->ghost_meter;
            if (hold_exceeds_ticks(input->hold_duration_ticks,
                                   state->profile.ghost_burnout_ticks,
                                   modifiers->window_scale_q16)) {
                state->ghost_active = 0U;
                state->ghost_meter = 0U;
                state->status.combo = 0U;
            }
        }
    } else {
        if (action_pressed != 0U && lockout_was_active == 0) {
            const uint32_t anti_spam = scale_ticks(state->profile.pulse_anti_spam_ticks,
                                                   modifiers->window_scale_q16);
            const uint32_t lockout = scale_ticks(state->profile.pulse_lockout_ticks,
                                                 modifiers->window_scale_q16);
            const int too_fast = state->pulse_seen_action != 0U && anti_spam > 0U &&
                state->tick_index - state->pulse_last_action_tick < (uint64_t)anti_spam;
            state->pulse_seen_action = 1U;
            state->pulse_last_action_tick = state->tick_index;
            if (too_fast != 0) {
                state->pulse_latches = 0U;
                state->status.combo = 0U;
                state->status.lockout_remaining = lockout;
            } else if ((input->pressed_this_frame & DAK_ARCADE1B_ON_BEAT) != 0U) {
                if (state->pulse_latches < 4U) ++state->pulse_latches;
                if (state->status.combo < UINT32_MAX) ++state->status.combo;
                score_add(state, 10U);
                if (state->pulse_latches == 4U) {
                    state->status.completed_loop = 1U;
                    if (state->phase == (uint32_t)DAK_ARCADE1B_LOOP_B) {
                        state->pulse_master_lock = 1U;
                    }
                }
            } else {
                state->pulse_latches = 0U;
                state->status.combo = 0U;
                state->status.lockout_remaining = lockout;
            }
        }
    }

    resolve_one_queued_action(state);
    if ((input->pressed_this_frame & DAK_ARCADE1B_COMPLETE_LOOP) != 0U ||
        state->status.completed_loop != 0U) {
        advance_phase(state);
    }
    if (state->status.player_hp <= 0 || state->status.opponent_hp <= 0) {
        state->status.game_over = 1U;
    }
    return DAK_ARCADE1B_OK;
}

uint32_t dak_arcade1b_crc32(const void *data, size_t size) {
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t crc = UINT32_C(0xFFFFFFFF);
    size_t index;
    uint32_t bit;
    if (data == NULL && size != 0U) return 0U;
    for (index = 0U; index < size; ++index) {
        crc ^= bytes[index];
        for (bit = 0U; bit < 8U; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
            crc = (crc >> 1U) ^ (UINT32_C(0xEDB88320) & mask);
        }
    }
    return ~crc;
}

#define XXH64_P1 UINT64_C(11400714785074694791)
#define XXH64_P2 UINT64_C(14029467366897019727)
#define XXH64_P3 UINT64_C(1609587929392839161)
#define XXH64_P4 UINT64_C(9650029242287828579)
#define XXH64_P5 UINT64_C(2870177450012600261)

static uint64_t rotate_left64(uint64_t value, uint32_t count) {
    return (value << count) | (value >> (64U - count));
}

static uint64_t read_u64_le(const uint8_t *bytes) {
    return (uint64_t)bytes[0] |
           ((uint64_t)bytes[1] << 8U) |
           ((uint64_t)bytes[2] << 16U) |
           ((uint64_t)bytes[3] << 24U) |
           ((uint64_t)bytes[4] << 32U) |
           ((uint64_t)bytes[5] << 40U) |
           ((uint64_t)bytes[6] << 48U) |
           ((uint64_t)bytes[7] << 56U);
}

static uint32_t read_u32_le(const uint8_t *bytes) {
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8U) |
           ((uint32_t)bytes[2] << 16U) |
           ((uint32_t)bytes[3] << 24U);
}

static uint64_t xxh64_round(uint64_t accumulator, uint64_t input) {
    accumulator += input * XXH64_P2;
    accumulator = rotate_left64(accumulator, 31U);
    return accumulator * XXH64_P1;
}

static uint64_t xxh64_merge(uint64_t accumulator, uint64_t value) {
    accumulator ^= xxh64_round(0U, value);
    return accumulator * XXH64_P1 + XXH64_P4;
}

uint64_t dak_arcade1b_xxhash64(const void *data, size_t size, uint64_t seed) {
    static const uint8_t empty_byte = 0U;
    const uint8_t *cursor;
    const uint8_t *end;
    uint64_t hash;
    size_t remaining = size;
    if (data == NULL && size != 0U) return 0U;
    cursor = data == NULL ? &empty_byte : (const uint8_t *)data;
    end = cursor + size;

    if (remaining >= 32U) {
        const uint8_t *const limit = end - 32;
        uint64_t v1 = seed + XXH64_P1 + XXH64_P2;
        uint64_t v2 = seed + XXH64_P2;
        uint64_t v3 = seed;
        uint64_t v4 = seed - XXH64_P1;
        do {
            v1 = xxh64_round(v1, read_u64_le(cursor)); cursor += 8;
            v2 = xxh64_round(v2, read_u64_le(cursor)); cursor += 8;
            v3 = xxh64_round(v3, read_u64_le(cursor)); cursor += 8;
            v4 = xxh64_round(v4, read_u64_le(cursor)); cursor += 8;
        } while (cursor <= limit);
        hash = rotate_left64(v1, 1U) + rotate_left64(v2, 7U) +
               rotate_left64(v3, 12U) + rotate_left64(v4, 18U);
        hash = xxh64_merge(hash, v1);
        hash = xxh64_merge(hash, v2);
        hash = xxh64_merge(hash, v3);
        hash = xxh64_merge(hash, v4);
    } else {
        hash = seed + XXH64_P5;
    }

    hash += (uint64_t)size;
    while ((size_t)(end - cursor) >= 8U) {
        const uint64_t lane = xxh64_round(0U, read_u64_le(cursor));
        hash ^= lane;
        hash = rotate_left64(hash, 27U) * XXH64_P1 + XXH64_P4;
        cursor += 8;
    }
    if ((size_t)(end - cursor) >= 4U) {
        hash ^= (uint64_t)read_u32_le(cursor) * XXH64_P1;
        hash = rotate_left64(hash, 23U) * XXH64_P2 + XXH64_P3;
        cursor += 4;
    }
    while (cursor < end) {
        hash ^= (uint64_t)(*cursor) * XXH64_P5;
        hash = rotate_left64(hash, 11U) * XXH64_P1;
        ++cursor;
    }

    hash ^= hash >> 33U;
    hash *= XXH64_P2;
    hash ^= hash >> 29U;
    hash *= XXH64_P3;
    hash ^= hash >> 32U;
    return hash;
}

DakArcade1BResult dak_arcade1b_snapshot_capture(
    const DakArcade1BState *state, DakArcade1BSnapshot *snapshot_out
) {
    if (!state_valid(state) || snapshot_out == NULL) return DAK_ARCADE1B_INVALID_ARGUMENT;
    memset(snapshot_out, 0, sizeof(*snapshot_out));
    snapshot_out->magic = DAK_ARCADE1B_SNAPSHOT_MAGIC;
    snapshot_out->version = 1U;
    snapshot_out->struct_size = (uint32_t)sizeof(*snapshot_out);
    snapshot_out->state = *state;
    snapshot_out->crc32 = dak_arcade1b_crc32(&snapshot_out->state,
                                             sizeof(snapshot_out->state));
    return DAK_ARCADE1B_OK;
}

DakArcade1BResult dak_arcade1b_snapshot_restore(
    DakArcade1BState *state, const DakArcade1BSnapshot *snapshot
) {
    if (state == NULL || snapshot == NULL) return DAK_ARCADE1B_INVALID_ARGUMENT;
    if (snapshot->magic != DAK_ARCADE1B_SNAPSHOT_MAGIC ||
        snapshot->version != 1U ||
        snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->crc32 != dak_arcade1b_crc32(&snapshot->state, sizeof(snapshot->state)) ||
        !state_valid(&snapshot->state)) {
        return DAK_ARCADE1B_SNAPSHOT_CORRUPT;
    }
    *state = snapshot->state;
    return DAK_ARCADE1B_OK;
}

DakArcade1BResult dak_arcade1b_state_digest64(
    const DakArcade1BState *state, uint64_t *digest_out
) {
    DakArcade1BSnapshot snapshot;
    DakArcade1BResult result;
    if (digest_out == NULL) return DAK_ARCADE1B_INVALID_ARGUMENT;
    result = dak_arcade1b_snapshot_capture(state, &snapshot);
    if (result != DAK_ARCADE1B_OK) return result;
    *digest_out = dak_arcade1b_xxhash64(&snapshot.state,
                                        sizeof(snapshot.state), 0U);
    return DAK_ARCADE1B_OK;
}

DakArcade1BResult dak_arcade1b_state_digest(
    const DakArcade1BState *state, uint32_t *digest_out
) {
    DakArcade1BSnapshot snapshot;
    DakArcade1BResult result;
    if (digest_out == NULL) return DAK_ARCADE1B_INVALID_ARGUMENT;
    result = dak_arcade1b_snapshot_capture(state, &snapshot);
    if (result != DAK_ARCADE1B_OK) return result;
    *digest_out = snapshot.crc32;
    return DAK_ARCADE1B_OK;
}
