#include "rift_warden/fixed_duel.h"

#include <limits.h>
#include <string.h>

#define RW_MS_TICKS(ms) ((uint16_t)(((uint32_t)(ms) * RW_TICK_RATE_HZ + 999u) / 1000u))
#define RW_MIN_U32(a, b) ((a) < (b) ? (a) : (b))
#define RW_MAX_U32(a, b) ((a) > (b) ? (a) : (b))

typedef struct RwAttackDef {
    uint16_t windup_ticks;
    uint16_t active_ticks;
    uint16_t recovery_ticks;
    uint16_t damage;
    uint16_t sequence_length;
    uint16_t sequence_gap_a;
    uint16_t sequence_gap_b;
    uint8_t shape;
    uint8_t echo_afterimage;
    uint8_t unblockable;
    uint8_t empty_guard;
} RwAttackDef;

static RwAttackDef attack_definition(RwBossAttack attack)
{
    RwAttackDef def;
    memset(&def, 0, sizeof(def));
    def.sequence_length = 1u;
    switch (attack) {
    case RW_ATTACK_BELL_STRIKE:
        def.windup_ticks = RW_MS_TICKS(700u);
        def.active_ticks = RW_MS_TICKS(200u);
        def.recovery_ticks = RW_MS_TICKS(450u);
        def.damage = 125u;
        def.shape = RW_ATTACK_SHAPE_HIGH;
        break;
    case RW_ATTACK_IRON_VERDICT:
        def.windup_ticks = RW_MS_TICKS(400u);
        def.active_ticks = RW_MS_TICKS(150u);
        def.recovery_ticks = RW_MS_TICKS(380u);
        def.damage = 85u;
        def.shape = RW_ATTACK_SHAPE_THRUST;
        break;
    case RW_ATTACK_BROKEN_CROWN:
        def.windup_ticks = RW_MS_TICKS(650u);
        def.active_ticks = RW_MS_TICKS(220u);
        def.recovery_ticks = RW_MS_TICKS(450u);
        def.damage = 105u;
        def.shape = RW_ATTACK_SHAPE_SWEEP;
        break;
    case RW_ATTACK_DOUBLE_RUIN:
        def.windup_ticks = RW_MS_TICKS(500u);
        def.active_ticks = RW_MS_TICKS(120u);
        def.recovery_ticks = RW_MS_TICKS(320u);
        def.damage = 95u;
        def.sequence_length = 2u;
        def.sequence_gap_a = RW_MS_TICKS(600u);
        def.shape = RW_ATTACK_SHAPE_THRUST;
        break;
    case RW_ATTACK_RIFT_ECHO:
        def.windup_ticks = RW_MS_TICKS(550u);
        def.active_ticks = RW_MS_TICKS(160u);
        def.recovery_ticks = RW_MS_TICKS(400u);
        def.damage = 90u;
        def.sequence_length = 2u;
        def.sequence_gap_a = RW_MS_TICKS(300u);
        def.shape = RW_ATTACK_SHAPE_SWEEP;
        def.echo_afterimage = 1u;
        break;
    case RW_ATTACK_HOLLOW_BELL:
        def.windup_ticks = RW_MS_TICKS(620u);
        def.active_ticks = RW_MS_TICKS(180u);
        def.recovery_ticks = RW_MS_TICKS(420u);
        def.damage = 110u;
        def.shape = RW_ATTACK_SHAPE_PROJECTILE;
        break;
    case RW_ATTACK_KINGS_MEASURE:
        def.windup_ticks = RW_MS_TICKS(420u);
        def.active_ticks = RW_MS_TICKS(110u);
        def.recovery_ticks = RW_MS_TICKS(260u);
        def.damage = 100u;
        def.sequence_length = 3u;
        def.sequence_gap_a = RW_MS_TICKS(300u);
        def.sequence_gap_b = RW_MS_TICKS(500u);
        def.shape = RW_ATTACK_SHAPE_SWEEP;
        break;
    case RW_ATTACK_EMPTY_GUARD:
        def.windup_ticks = RW_MS_TICKS(520u);
        def.active_ticks = RW_MS_TICKS(100u);
        def.recovery_ticks = RW_MS_TICKS(520u);
        def.damage = 80u;
        def.shape = RW_ATTACK_SHAPE_BAIT;
        def.empty_guard = 1u;
        break;
    case RW_ATTACK_FINAL_SILENCE:
        def.windup_ticks = RW_MS_TICKS(100u);
        def.active_ticks = RW_MS_TICKS(180u);
        def.recovery_ticks = RW_MS_TICKS(650u);
        def.damage = 220u;
        def.shape = RW_ATTACK_SHAPE_UNBLOCKABLE;
        def.unblockable = 1u;
        break;
    default:
        break;
    }
    return def;
}

static uint8_t attack_for_phase(RwPhase phase, uint32_t cursor)
{
    static const uint8_t phase_one[] = {
        RW_ATTACK_BELL_STRIKE, RW_ATTACK_IRON_VERDICT, RW_ATTACK_BROKEN_CROWN
    };
    static const uint8_t phase_two[] = {
        RW_ATTACK_DOUBLE_RUIN, RW_ATTACK_RIFT_ECHO, RW_ATTACK_HOLLOW_BELL
    };
    static const uint8_t phase_three[] = {
        RW_ATTACK_KINGS_MEASURE, RW_ATTACK_EMPTY_GUARD, RW_ATTACK_FINAL_SILENCE
    };
    if (phase == RW_PHASE_EXAMINATION)
        return phase_one[cursor % (uint32_t)(sizeof(phase_one) / sizeof(phase_one[0]))];
    if (phase == RW_PHASE_FRACTURE)
        return phase_two[cursor % (uint32_t)(sizeof(phase_two) / sizeof(phase_two[0]))];
    return phase_three[cursor % (uint32_t)(sizeof(phase_three) / sizeof(phase_three[0]))];
}

static uint8_t action_priority(uint8_t action)
{
    switch ((RwAction)action) {
    case RW_ACTION_COUNTER: return 5u;
    case RW_ACTION_PARRY: return 4u;
    case RW_ACTION_SHIFT: return 3u;
    case RW_ACTION_STRIKE: return 2u;
    case RW_ACTION_SPACING_LEFT:
    case RW_ACTION_SPACING_RIGHT:
    case RW_ACTION_SPACING_FORWARD:
    case RW_ACTION_SPACING_BACK: return 1u;
    default: return 0u;
    }
}

static int32_t clamp_q15(int32_t value)
{
    if (value < -32767) return -32767;
    if (value > 32767) return 32767;
    return value;
}

static void set_body_pose(RwState *state, int16_t twist, int16_t dip,
                          int16_t lean, int16_t weight)
{
    state->torso_twist_q15 = twist;
    state->shoulder_dip_q15 = dip;
    state->head_lean_q15 = lean;
    state->weight_shift_q15 = weight;
}

static void update_body_pose(RwState *state)
{
    state->torso_twist_q15 = (int16_t)((int32_t)state->torso_twist_q15 * 7 / 8);
    state->shoulder_dip_q15 = (int16_t)((int32_t)state->shoulder_dip_q15 * 7 / 8);
    state->head_lean_q15 = (int16_t)((int32_t)state->head_lean_q15 * 7 / 8);
    state->weight_shift_q15 = (int16_t)((int32_t)state->weight_shift_q15 * 7 / 8);
    state->stance_bias_x_q15 = (int16_t)((int32_t)state->stance_bias_x_q15 * 31 / 32);
    state->stance_bias_z_q15 = (int16_t)((int32_t)state->stance_bias_z_q15 * 31 / 32);
}

static void update_phase(RwState *state)
{
    const uint32_t phase_two = (state->boss_max_health * 66u) / 100u;
    const uint32_t phase_three = (state->boss_max_health * 33u) / 100u;
    uint8_t next_phase = RW_PHASE_EXAMINATION;
    if (state->boss_health <= phase_three) next_phase = RW_PHASE_LAST_WARDEN;
    else if (state->boss_health <= phase_two) next_phase = RW_PHASE_FRACTURE;
    if (next_phase != state->phase) {
        state->phase = next_phase;
        state->event_mask |= RW_EVENT_PHASE_CHANGED;
        state->attack_cursor = 0u;
        state->boss_mode = RW_BOSS_IDLE;
        state->telegraph_remaining = 0u;
        state->active_remaining = 0u;
        state->recovery_remaining = 0u;
        state->sequence_gap_remaining = 0u;
        state->parry_armed = 0u;
        state->shift_armed = 0u;
        state->echo_afterimage = 0u;
    }
}

static uint16_t scaled_ticks(uint16_t base, int16_t scale_permille)
{
    uint32_t result = ((uint32_t)base * 1000u) / (uint32_t)scale_permille;
    if (result == 0u) result = 1u;
    if (result > UINT16_MAX) result = UINT16_MAX;
    return (uint16_t)result;
}

static void begin_boss_attack(RwState *state)
{
    const uint32_t cursor = state->attack_cursor++;
    const RwBossAttack attack = (RwBossAttack)attack_for_phase(
        (RwPhase)state->phase, cursor);
    RwAttackDef def = attack_definition(attack);
    uint16_t windup;

    if (attack == RW_ATTACK_BROKEN_CROWN)
        def.windup_ticks = RW_MS_TICKS(500u + (cursor % 5u) * 100u);

    windup = scaled_ticks(def.windup_ticks, state->adaptive_scale_permille);
    if (state->phase == RW_PHASE_LAST_WARDEN)
        windup = scaled_ticks(windup, 1250);
    if (state->rage_active != 0u)
        windup = scaled_ticks(windup, 1300);
    state->boss_attack = (uint8_t)attack;
    state->boss_attack_shape = def.shape;
    state->sequence_length = def.sequence_length;
    state->sequence_step = 0u;
    state->sequence_gap_remaining = 0u;
    state->echo_afterimage = 0u;
    state->empty_guard_active = def.empty_guard;
    state->telegraph_remaining = windup;
    state->active_remaining = 0u;
    state->recovery_remaining = 0u;
    state->parry_armed = 0u;
    state->shift_armed = 0u;
    state->parry_quality = 0u;
    state->boss_mode = RW_BOSS_TELEGRAPH;
    state->event_mask |= RW_EVENT_ATTACK_TELEGRAPH;
    if (def.echo_afterimage != 0u) state->event_mask |= RW_EVENT_ECHO_TELL;
    if (def.empty_guard != 0u) state->event_mask |= RW_EVENT_GUARD_BAIT;
}

static void update_adaptive_scale(RwState *state)
{
    uint32_t total = state->parries_attempted + state->shifts_attempted;
    uint32_t successes = state->parries_successful + state->shifts_successful;
    uint32_t ratio;
    if (total < 4u) return;
    ratio = (successes * 1000u) / total;
    if (ratio >= 750u) state->adaptive_scale_permille = 1150;
    else if (ratio <= 350u) state->adaptive_scale_permille = 850;
    else state->adaptive_scale_permille = (int16_t)(850u + ((ratio - 350u) * 300u) / 400u);
    if (state->adaptive_scale_permille < 850) state->adaptive_scale_permille = 850;
    if (state->adaptive_scale_permille > 1150) state->adaptive_scale_permille = 1150;
}

static void player_take_hit(RwState *state, uint32_t damage)
{
    state->player_health = damage >= state->player_health ? 0u : state->player_health - damage;
    state->consecutive_hits = 0u;
    state->player_combo_count = 0u;
    state->player_combo_multiplier_permille = 1000u;
    state->counter_available = 0u;
    state->strike_pending = 0u;
    state->player_strike_ticks = 0u;
    state->parry_armed = 0u;
    state->shift_armed = 0u;
    state->event_mask |= RW_EVENT_PLAYER_HIT;
    if (state->player_health == 0u) {
        state->defeated = 1u;
        state->event_mask |= RW_EVENT_PLAYER_DEFEATED;
    }
}

static void boss_take_hit(RwState *state, uint32_t damage, int counter)
{
    state->boss_health = damage >= state->boss_health ? 0u : state->boss_health - damage;
    state->event_mask |= RW_EVENT_BOSS_HIT;
    if (counter != 0) {
        state->boss_stagger_ticks = RW_MS_TICKS(900u);
        state->recovery_remaining = RW_MS_TICKS(900u);
        state->counters_landed++;
        state->event_mask |= RW_EVENT_COUNTER;
    } else {
        state->boss_stagger_ticks = RW_MS_TICKS(180u);
    }
    state->consecutive_hits++;
    if (state->consecutive_hits >= 5u && state->rage_active == 0u) {
        state->rage_active = 1u;
        state->event_mask |= RW_EVENT_RAGE_STARTED;
    }
    update_phase(state);
    if (state->boss_health == 0u) {
        state->boss_mode = RW_BOSS_DEFEATED;
        state->defeated = 1u;
        state->counter_available = 0u;
        state->event_mask |= RW_EVENT_BOSS_DEFEATED;
    }
}

static void resolve_defense(RwState *state)
{
    const RwAttackDef def = attack_definition((RwBossAttack)state->boss_attack);
    const uint8_t matching_shift =
        (state->boss_attack_shape == RW_ATTACK_SHAPE_HIGH && state->armed_shift_kind == RW_SHIFT_SLIP) ||
        (state->boss_attack_shape == RW_ATTACK_SHAPE_SWEEP && state->armed_shift_kind == RW_SHIFT_PIVOT) ||
        (state->boss_attack_shape == RW_ATTACK_SHAPE_THRUST &&
         (state->armed_shift_kind == RW_SHIFT_SLIP || state->armed_shift_kind == RW_SHIFT_PIVOT)) ||
        ((state->boss_attack_shape == RW_ATTACK_SHAPE_PROJECTILE ||
          state->boss_attack_shape == RW_ATTACK_SHAPE_UNBLOCKABLE) &&
          state->armed_shift_kind == RW_SHIFT_RIFT);

    if (state->parry_armed != 0u && def.unblockable == 0u) {
        state->parries_successful++;
        state->boss_stagger_ticks = state->parry_quality == 2u
            ? RW_MS_TICKS(750u) : RW_MS_TICKS(350u);
        state->counter_available = state->parry_quality == 2u ? 1u : 0u;
        state->counter_elapsed_ticks = 0u;
        if (state->parry_quality == 2u) {
            state->event_mask |= RW_EVENT_PERFECT_PARRY;
        }
        state->boss_mode = RW_BOSS_STAGGERED;
        state->recovery_remaining = 0u;
        state->parry_armed = 0u;
        state->shift_armed = 0u;
        update_adaptive_scale(state);
        return;
    }
    if (state->shift_armed != 0u && matching_shift != 0u) {
        state->shifts_successful++;
        state->boss_stagger_ticks = RW_MS_TICKS(750u);
        state->counter_available = 1u;
        state->counter_elapsed_ticks = 0u;
        state->invulnerability_ticks = RW_MS_TICKS(150u);
        state->boss_mode = RW_BOSS_STAGGERED;
        state->recovery_remaining = 0u;
        state->shift_armed = 0u;
        state->parry_armed = 0u;
        state->event_mask |= RW_EVENT_PERFECT_SHIFT;
        set_body_pose(state, 0, -22000, 18000, -12000);
        update_adaptive_scale(state);
        return;
    }
    player_take_hit(state, def.damage);
    state->boss_mode = RW_BOSS_RECOVERY;
    state->recovery_remaining = scaled_ticks(def.recovery_ticks, state->adaptive_scale_permille);
    if (state->rage_active != 0u)
        state->recovery_remaining = (uint16_t)RW_MIN_U32(
            UINT16_MAX, ((uint32_t)state->recovery_remaining * 1250u) / 1000u);
    state->event_mask |= RW_EVENT_ATTACK_RECOVERED;
}

static void start_sequence_member(RwState *state)
{
    const RwAttackDef def = attack_definition((RwBossAttack)state->boss_attack);
    uint16_t windup = scaled_ticks(def.windup_ticks, state->adaptive_scale_permille);
    if (state->boss_attack == RW_ATTACK_DOUBLE_RUIN && state->sequence_step > 0u)
        windup = RW_MS_TICKS(250u);
    if (state->boss_attack == RW_ATTACK_RIFT_ECHO && state->sequence_step > 0u)
        windup = RW_MS_TICKS(150u);
    if (state->phase == RW_PHASE_LAST_WARDEN)
        windup = scaled_ticks(windup, 1250);
    if (state->rage_active != 0u)
        windup = scaled_ticks(windup, 1300);
    state->telegraph_remaining = windup;
    state->active_remaining = 0u;
    state->recovery_remaining = 0u;
    state->parry_armed = 0u;
    state->shift_armed = 0u;
    state->parry_quality = 0u;
    state->boss_mode = RW_BOSS_TELEGRAPH;
    if (def.echo_afterimage != 0u && state->sequence_step != 0u) {
        state->echo_afterimage = 1u;
        state->event_mask |= RW_EVENT_ECHO_TELL;
    }
    state->event_mask |= RW_EVENT_ATTACK_TELEGRAPH;
}

static void resolve_pending_strike(RwState *state, const RwConfig *config)
{
    static const uint16_t base_damage = 80u;
    uint16_t chain;
    uint16_t multiplier;
    uint32_t damage;

    if (state->strike_pending == 0u) return;
    state->strike_pending = 0u;
    state->player_strike_ticks = 0u;

    if (state->boss_mode != RW_BOSS_RECOVERY &&
        state->boss_mode != RW_BOSS_STAGGERED) {
        state->player_combo_count = 0u;
        state->player_combo_multiplier_permille = 1000u;
        return;
    }

    chain = state->player_combo_count >= 3u ? 0u : state->player_combo_count;
    multiplier = (uint16_t)(1000u + chain * 250u);
    damage = ((uint32_t)base_damage * multiplier) / 1000u;
    boss_take_hit(state, damage, 0);
    state->player_combo_count = (uint16_t)(chain + 1u);
    state->player_combo_multiplier_permille = multiplier;
    state->combo_timeout_ticks = config->combo_timeout_ticks;
    state->event_mask |= RW_EVENT_COMBO;
}

static void process_action(RwState *state, const RwConfig *config, RwInput input)
{
    const RwAction action = (RwAction)input.action;
    if (action == RW_ACTION_SPACING_LEFT) {
        state->stance_bias_x_q15 = (int16_t)clamp_q15((int32_t)state->stance_bias_x_q15 - 8192);
        return;
    }
    if (action == RW_ACTION_SPACING_RIGHT) {
        state->stance_bias_x_q15 = (int16_t)clamp_q15((int32_t)state->stance_bias_x_q15 + 8192);
        return;
    }
    if (action == RW_ACTION_SPACING_FORWARD) {
        state->stance_bias_z_q15 = (int16_t)clamp_q15((int32_t)state->stance_bias_z_q15 + 8192);
        return;
    }
    if (action == RW_ACTION_SPACING_BACK) {
        state->stance_bias_z_q15 = (int16_t)clamp_q15((int32_t)state->stance_bias_z_q15 - 8192);
        return;
    }

    if (action == RW_ACTION_STRIKE) {
        if (state->boss_attack == RW_ATTACK_EMPTY_GUARD &&
            state->boss_mode == RW_BOSS_TELEGRAPH && state->empty_guard_active != 0u) {
            player_take_hit(state, 60u);
            state->event_mask |= RW_EVENT_GUARD_BAIT;
            return;
        }
        if ((state->boss_mode == RW_BOSS_RECOVERY ||
             state->boss_mode == RW_BOSS_STAGGERED) &&
            state->strike_pending == 0u) {
            state->strike_pending = 1u;
            state->player_strike_ticks = config->strike_startup_ticks;
        } else if (state->boss_mode != RW_BOSS_RECOVERY &&
                   state->boss_mode != RW_BOSS_STAGGERED) {
            state->player_combo_count = 0u;
            state->player_combo_multiplier_permille = 1000u;
        }
        return;
    }
    if (action == RW_ACTION_PARRY) {
        state->parries_attempted++;
        if (state->boss_mode == RW_BOSS_TELEGRAPH &&
            state->telegraph_remaining <= config->normal_parry_ticks) {
            state->parry_armed = 1u;
            state->parry_quality =
                state->telegraph_remaining <= config->perfect_parry_ticks ? 2u : 1u;
            set_body_pose(state, 6000, -9000, 5000, -4000);
        }
        return;
    }
    if (action == RW_ACTION_SHIFT) {
        state->shifts_attempted++;
        if (state->boss_mode == RW_BOSS_TELEGRAPH &&
            state->telegraph_remaining <= config->perfect_shift_ticks &&
            input.shift_kind >= RW_SHIFT_SLIP && input.shift_kind <= RW_SHIFT_RIFT) {
            state->shift_armed = 1u;
            state->armed_shift_kind = input.shift_kind;
            state->invulnerability_ticks = config->perfect_shift_ticks;
            if (input.shift_kind == RW_SHIFT_SLIP) set_body_pose(state, 0, -20000, 18000, -10000);
            else if (input.shift_kind == RW_SHIFT_PIVOT) set_body_pose(state, 22000, -6000, 10000, -8000);
            else set_body_pose(state, 0, 0, 0, 0);
        }
        return;
    }
    if (action == RW_ACTION_COUNTER) {
        if (state->counter_available != 0u &&
            state->counter_elapsed_ticks >= config->counter_window_start_ticks &&
            state->counter_elapsed_ticks <= config->counter_window_end_ticks &&
            state->boss_mode == RW_BOSS_STAGGERED) {
            boss_take_hit(state, 240u, 1);
            state->counter_available = 0u;
            state->player_combo_count = 0u;
            state->player_combo_multiplier_permille = 1000u;
        }
    }
}

static void consume_input(RwState *state, const RwConfig *config)
{
    uint8_t index;
    int selected = -1;
    uint8_t best_priority = 0u;
    for (index = 0u; index < state->input_count; ++index) {
        const uint8_t priority = action_priority(state->input_queue[index].action);
        if (priority > best_priority) {
            best_priority = priority;
            selected = (int)index;
        }
    }
    if (selected >= 0) {
        RwInput input = state->input_queue[(uint8_t)selected];
        uint8_t write = 0u;
        for (index = 0u; index < state->input_count; ++index) {
            if ((int)index == selected) continue;
            state->input_queue[write++] = state->input_queue[index];
        }
        state->input_count = write;
        if (input.submitted_tick + config->input_buffer_ticks >= state->tick)
            process_action(state, config, input);
    } else if (state->input_count != 0u) {
        state->input_count = 0u;
    }
}

RwConfig rw_default_config(void)
{
    RwConfig config;
    memset(&config, 0, sizeof(config));
    config.tick_rate_hz = RW_TICK_RATE_HZ;
    config.player_max_health = RW_MAX_HEALTH;
    config.boss_max_health = RW_MAX_HEALTH;
    config.perfect_parry_ticks = RW_MS_TICKS(140u);
    config.normal_parry_ticks = RW_MS_TICKS(220u);
    config.perfect_shift_ticks = RW_MS_TICKS(150u);
    config.counter_window_start_ticks = RW_MS_TICKS(450u);
    config.counter_window_end_ticks = RW_MS_TICKS(650u);
    config.input_buffer_ticks = RW_INPUT_BUFFER_CAPACITY;
    config.strike_startup_ticks = RW_MS_TICKS(200u);
    config.combo_timeout_ticks = RW_MS_TICKS(420u);
    return config;
}

RwStatus rw_config_validate(const RwConfig *config)
{
    if (config == NULL || config->tick_rate_hz != RW_TICK_RATE_HZ ||
        config->player_max_health == 0u || config->boss_max_health == 0u ||
        config->player_max_health > RW_MAX_HEALTH ||
        config->boss_max_health > RW_MAX_HEALTH ||
        config->perfect_parry_ticks == 0u ||
        config->normal_parry_ticks < config->perfect_parry_ticks ||
        config->perfect_shift_ticks == 0u ||
        config->counter_window_start_ticks == 0u ||
        config->counter_window_end_ticks <= config->counter_window_start_ticks ||
        config->input_buffer_ticks == 0u ||
        config->input_buffer_ticks > RW_INPUT_BUFFER_CAPACITY ||
        config->strike_startup_ticks == 0u ||
        config->combo_timeout_ticks == 0u || config->reserved != 0u)
        return RW_INVALID_ARGUMENT;
    return RW_OK;
}

RwStatus rw_init(RwState *state, const RwConfig *config_in)
{
    RwConfig config;
    if (state == NULL) return RW_INVALID_ARGUMENT;
    config = config_in == NULL ? rw_default_config() : *config_in;
    if (rw_config_validate(&config) != RW_OK) return RW_INVALID_ARGUMENT;
    memset(state, 0, sizeof(*state));
    state->next_input_sequence = 1u;
    state->player_health = config.player_max_health;
    state->player_max_health = config.player_max_health;
    state->boss_health = config.boss_max_health;
    state->boss_max_health = config.boss_max_health;
    state->player_root_q16[0] = 0;
    state->player_root_q16[1] = 0;
    state->player_root_q16[2] = 0;
    state->boss_root_q16[0] = 0;
    state->boss_root_q16[1] = 0;
    state->boss_root_q16[2] = RW_BOSS_DISTANCE_Q16;
    state->phase = RW_PHASE_EXAMINATION;
    state->boss_mode = RW_BOSS_IDLE;
    state->adaptive_scale_permille = 1000;
    state->player_combo_multiplier_permille = 1000u;
    return RW_OK;
}

RwStatus rw_submit_action(RwState *state, RwAction action, RwShiftKind shift_kind)
{
    RwInput *input;
    if (state == NULL || action < RW_ACTION_STRIKE ||
        action > RW_ACTION_SPACING_BACK ||
        (action == RW_ACTION_SHIFT &&
         (shift_kind < RW_SHIFT_SLIP || shift_kind > RW_SHIFT_RIFT)) ||
        (action != RW_ACTION_SHIFT && shift_kind != RW_SHIFT_NONE))
        return RW_INVALID_ARGUMENT;
    if (state->input_count >= RW_INPUT_BUFFER_CAPACITY ||
        state->next_input_sequence == UINT64_MAX)
        return RW_CAPACITY_EXCEEDED;
    input = &state->input_queue[state->input_count++];
    memset(input, 0, sizeof(*input));
    input->sequence = state->next_input_sequence++;
    input->submitted_tick = state->tick;
    input->action = (uint8_t)action;
    input->shift_kind = (uint8_t)shift_kind;
    input->pressed = 1u;
    return RW_OK;
}

RwStatus rw_step(RwState *state, const RwConfig *config_in)
{
    RwConfig config;
    RwAttackDef def;
    if (state == NULL) return RW_INVALID_ARGUMENT;
    config = config_in == NULL ? rw_default_config() : *config_in;
    if (rw_config_validate(&config) != RW_OK || rw_validate_state(state) != RW_OK)
        return RW_INVALID_ARGUMENT;
    if (state->defeated != 0u || state->boss_mode == RW_BOSS_DEFEATED) return RW_OK;
    if (state->tick == UINT64_MAX) return RW_ILLEGAL_STATE;

    ++state->tick;
    state->event_mask = RW_EVENT_NONE;
    update_body_pose(state);
    if (state->invulnerability_ticks > 0u) --state->invulnerability_ticks;
    if (state->combo_timeout_ticks > 0u) {
        --state->combo_timeout_ticks;
        if (state->combo_timeout_ticks == 0u) {
            state->player_combo_count = 0u;
            state->player_combo_multiplier_permille = 1000u;
        }
    }
    if (state->counter_available != 0u) {
        ++state->counter_elapsed_ticks;
        if (state->counter_elapsed_ticks > config.counter_window_end_ticks) {
            state->counter_available = 0u;
        }
    }
    if (state->strike_pending != 0u && state->player_strike_ticks > 0u)
        --state->player_strike_ticks;
    if (state->strike_pending != 0u && state->player_strike_ticks == 0u)
        resolve_pending_strike(state, &config);
    consume_input(state, &config);

    if (state->boss_stagger_ticks > 0u) {
        --state->boss_stagger_ticks;
        if (state->boss_mode == RW_BOSS_STAGGERED && state->boss_stagger_ticks == 0u) {
            state->boss_mode = RW_BOSS_IDLE;
            state->counter_available = 0u;
        }
    }

    switch ((RwBossMode)state->boss_mode) {
    case RW_BOSS_IDLE:
        begin_boss_attack(state);
        break;
    case RW_BOSS_TELEGRAPH:
        if (state->telegraph_remaining > 0u) --state->telegraph_remaining;
        if (state->telegraph_remaining == 0u) {
            state->boss_mode = RW_BOSS_ACTIVE;
            state->active_remaining = attack_definition((RwBossAttack)state->boss_attack).active_ticks;
            state->event_mask |= RW_EVENT_ATTACK_ACTIVE;
            resolve_defense(state);
        }
        break;
    case RW_BOSS_ACTIVE:
        if (state->active_remaining > 0u) --state->active_remaining;
        if (state->active_remaining == 0u) {
            def = attack_definition((RwBossAttack)state->boss_attack);
            state->boss_mode = RW_BOSS_RECOVERY;
            state->recovery_remaining = scaled_ticks(def.recovery_ticks, state->adaptive_scale_permille);
            if ((state->boss_attack == RW_ATTACK_DOUBLE_RUIN ||
                 state->boss_attack == RW_ATTACK_RIFT_ECHO) &&
                state->sequence_step == 0u) {
                state->recovery_remaining = 1u;
            } else if (state->phase == RW_PHASE_EXAMINATION &&
                       state->attack_cursor != 0u && state->attack_cursor % 3u == 0u) {
                state->recovery_remaining = (uint16_t)RW_MIN_U32(
                    UINT16_MAX,
                    (uint32_t)state->recovery_remaining + RW_MS_TICKS(500u));
            }
            if (state->rage_active != 0u)
                state->recovery_remaining = (uint16_t)RW_MIN_U32(
                    UINT16_MAX, ((uint32_t)state->recovery_remaining * 1250u) / 1000u);
            state->event_mask |= RW_EVENT_ATTACK_RECOVERED;
        }
        break;
    case RW_BOSS_RECOVERY:
        if (state->recovery_remaining > 0u) --state->recovery_remaining;
        if (state->recovery_remaining == 0u) {
            if ((uint32_t)state->sequence_step + 1u < state->sequence_length) {
                def = attack_definition((RwBossAttack)state->boss_attack);
                ++state->sequence_step;
                state->sequence_gap_remaining =
                    state->sequence_step == 1u ? def.sequence_gap_a : def.sequence_gap_b;
                state->boss_mode = RW_BOSS_SEQUENCE_GAP;
            } else {
                state->boss_mode = RW_BOSS_IDLE;
                state->event_mask |= RW_EVENT_ATTACK_RECOVERED;
            }
        }
        break;
    case RW_BOSS_SEQUENCE_GAP:
        if (state->sequence_gap_remaining > 0u) --state->sequence_gap_remaining;
        if (state->sequence_gap_remaining == 0u) start_sequence_member(state);
        break;
    case RW_BOSS_STAGGERED:
        break;
    case RW_BOSS_DEFEATED:
        break;
    default:
        return RW_ILLEGAL_STATE;
    }
    update_phase(state);
    return rw_validate_state(state);
}

RwStatus rw_validate_state(const RwState *state)
{
    if (state == NULL || state->phase < RW_PHASE_EXAMINATION ||
        state->phase > RW_PHASE_LAST_WARDEN ||
        state->boss_mode > RW_BOSS_DEFEATED ||
        state->input_count > RW_INPUT_BUFFER_CAPACITY ||
        state->player_health > state->player_max_health ||
        state->boss_health > state->boss_max_health ||
        state->player_max_health == 0u || state->boss_max_health == 0u ||
        state->adaptive_scale_permille < 850 ||
        state->adaptive_scale_permille > 1150 ||
        state->player_combo_count > 3u ||
        state->strike_pending > 1u ||
        state->player_combo_multiplier_permille < 1000u ||
        state->player_combo_multiplier_permille > 1500u ||
        state->player_root_q16[0] != 0 || state->player_root_q16[1] != 0 ||
        state->player_root_q16[2] != 0 ||
        state->boss_root_q16[0] != 0 || state->boss_root_q16[1] != 0 ||
        state->boss_root_q16[2] != RW_BOSS_DISTANCE_Q16 ||
        state->stance_bias_x_q15 < -32767 || state->stance_bias_x_q15 > 32767 ||
        state->stance_bias_z_q15 < -32767 || state->stance_bias_z_q15 > 32767)
        return RW_ILLEGAL_STATE;
    return RW_OK;
}

static uint64_t hash_byte(uint64_t hash, uint8_t value)
{
    return (hash ^ (uint64_t)value) * UINT64_C(1099511628211);
}

static uint64_t hash_u16(uint64_t hash, uint16_t value)
{
    hash = hash_byte(hash, (uint8_t)value);
    return hash_byte(hash, (uint8_t)(value >> 8u));
}

static uint64_t hash_u32(uint64_t hash, uint32_t value)
{
    unsigned shift;
    for (shift = 0u; shift < 32u; shift += 8u)
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    return hash;
}

static uint64_t hash_u64(uint64_t hash, uint64_t value)
{
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u)
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    return hash;
}

uint64_t rw_state_hash(const RwState *state)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    size_t index;
    if (state == NULL) return 0u;

    hash = hash_u64(hash, state->tick);
    hash = hash_u64(hash, state->next_input_sequence);
    hash = hash_u32(hash, state->player_health);
    hash = hash_u32(hash, state->player_max_health);
    hash = hash_u32(hash, state->boss_health);
    hash = hash_u32(hash, state->boss_max_health);
    hash = hash_u32(hash, state->attack_cursor);
    hash = hash_u32(hash, state->boss_stagger_ticks);
    hash = hash_u32(hash, state->counter_elapsed_ticks);
    hash = hash_u32(hash, state->player_strike_ticks);
    hash = hash_u32(hash, state->combo_timeout_ticks);
    hash = hash_u32(hash, state->consecutive_hits);
    hash = hash_u32(hash, state->parries_attempted);
    hash = hash_u32(hash, state->parries_successful);
    hash = hash_u32(hash, state->shifts_attempted);
    hash = hash_u32(hash, state->shifts_successful);
    hash = hash_u32(hash, state->counters_landed);
    hash = hash_u32(hash, state->event_mask);

    for (index = 0u; index < 3u; ++index) {
        hash = hash_u32(hash, (uint32_t)state->player_root_q16[index]);
        hash = hash_u32(hash, (uint32_t)state->boss_root_q16[index]);
    }
    hash = hash_u16(hash, (uint16_t)state->torso_twist_q15);
    hash = hash_u16(hash, (uint16_t)state->shoulder_dip_q15);
    hash = hash_u16(hash, (uint16_t)state->head_lean_q15);
    hash = hash_u16(hash, (uint16_t)state->weight_shift_q15);
    hash = hash_u16(hash, (uint16_t)state->stance_bias_x_q15);
    hash = hash_u16(hash, (uint16_t)state->stance_bias_z_q15);
    hash = hash_u16(hash, (uint16_t)state->adaptive_scale_permille);
    hash = hash_u16(hash, state->telegraph_remaining);
    hash = hash_u16(hash, state->active_remaining);
    hash = hash_u16(hash, state->recovery_remaining);
    hash = hash_u16(hash, state->sequence_gap_remaining);
    hash = hash_u16(hash, state->sequence_step);
    hash = hash_u16(hash, state->sequence_length);
    hash = hash_u16(hash, state->parry_quality);
    hash = hash_u16(hash, state->invulnerability_ticks);
    hash = hash_u16(hash, state->player_combo_count);
    hash = hash_u16(hash, state->player_combo_multiplier_permille);

    hash = hash_byte(hash, state->phase);
    hash = hash_byte(hash, state->boss_mode);
    hash = hash_byte(hash, state->boss_attack);
    hash = hash_byte(hash, state->boss_attack_shape);
    hash = hash_byte(hash, state->parry_armed);
    hash = hash_byte(hash, state->shift_armed);
    hash = hash_byte(hash, state->armed_shift_kind);
    hash = hash_byte(hash, state->counter_available);
    hash = hash_byte(hash, state->rage_active);
    hash = hash_byte(hash, state->echo_afterimage);
    hash = hash_byte(hash, state->empty_guard_active);
    hash = hash_byte(hash, state->defeated);
    hash = hash_byte(hash, state->strike_pending);
    hash = hash_byte(hash, state->input_count);

    for (index = 0u; index < state->input_count; ++index) {
        const RwInput *input = &state->input_queue[index];
        hash = hash_u64(hash, input->sequence);
        hash = hash_u64(hash, input->submitted_tick);
        hash = hash_byte(hash, input->action);
        hash = hash_byte(hash, input->shift_kind);
        hash = hash_byte(hash, input->pressed);
        hash = hash_byte(hash, input->reserved);
    }
    return hash;
}

const char *rw_phase_name(RwPhase phase)
{
    switch (phase) {
    case RW_PHASE_EXAMINATION: return "The Examination";
    case RW_PHASE_FRACTURE: return "The Fracture";
    case RW_PHASE_LAST_WARDEN: return "The Last Warden";
    default: return "Unknown Phase";
    }
}

const char *rw_attack_name(RwBossAttack attack)
{
    switch (attack) {
    case RW_ATTACK_BELL_STRIKE: return "Bell Strike";
    case RW_ATTACK_IRON_VERDICT: return "Iron Verdict";
    case RW_ATTACK_BROKEN_CROWN: return "Broken Crown";
    case RW_ATTACK_DOUBLE_RUIN: return "Double Ruin";
    case RW_ATTACK_RIFT_ECHO: return "Rift Echo";
    case RW_ATTACK_HOLLOW_BELL: return "Hollow Bell";
    case RW_ATTACK_KINGS_MEASURE: return "King's Measure";
    case RW_ATTACK_EMPTY_GUARD: return "Empty Guard";
    case RW_ATTACK_FINAL_SILENCE: return "Final Silence";
    default: return "Unknown Attack";
    }
}
