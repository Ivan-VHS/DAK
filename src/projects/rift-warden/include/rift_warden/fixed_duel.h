#ifndef RIFT_WARDEN_FIXED_DUEL_H
#define RIFT_WARDEN_FIXED_DUEL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RW_TICK_RATE_HZ 120u
#define RW_INPUT_BUFFER_CAPACITY 3u
#define RW_MAX_HEALTH 1000u
#define RW_Q16_ONE INT32_C(65536)
#define RW_BOSS_DISTANCE_Q16 (-INT32_C(294912))

typedef enum RwStatus {
    RW_OK = 0,
    RW_INVALID_ARGUMENT,
    RW_CAPACITY_EXCEEDED,
    RW_ILLEGAL_STATE
} RwStatus;

typedef enum RwAction {
    RW_ACTION_NONE = 0,
    RW_ACTION_STRIKE,
    RW_ACTION_PARRY,
    RW_ACTION_SHIFT,
    RW_ACTION_COUNTER,
    RW_ACTION_SPACING_LEFT,
    RW_ACTION_SPACING_RIGHT,
    RW_ACTION_SPACING_FORWARD,
    RW_ACTION_SPACING_BACK
} RwAction;

typedef enum RwShiftKind {
    RW_SHIFT_NONE = 0,
    RW_SHIFT_SLIP,
    RW_SHIFT_PIVOT,
    RW_SHIFT_RIFT
} RwShiftKind;

typedef enum RwPhase {
    RW_PHASE_EXAMINATION = 1,
    RW_PHASE_FRACTURE = 2,
    RW_PHASE_LAST_WARDEN = 3
} RwPhase;

typedef enum RwBossAttack {
    RW_ATTACK_BELL_STRIKE = 1,
    RW_ATTACK_IRON_VERDICT,
    RW_ATTACK_BROKEN_CROWN,
    RW_ATTACK_DOUBLE_RUIN,
    RW_ATTACK_RIFT_ECHO,
    RW_ATTACK_HOLLOW_BELL,
    RW_ATTACK_KINGS_MEASURE,
    RW_ATTACK_EMPTY_GUARD,
    RW_ATTACK_FINAL_SILENCE
} RwBossAttack;

typedef enum RwAttackShape {
    RW_ATTACK_SHAPE_HIGH = 1,
    RW_ATTACK_SHAPE_THRUST,
    RW_ATTACK_SHAPE_SWEEP,
    RW_ATTACK_SHAPE_PROJECTILE,
    RW_ATTACK_SHAPE_UNBLOCKABLE,
    RW_ATTACK_SHAPE_BAIT
} RwAttackShape;

typedef enum RwBossMode {
    RW_BOSS_IDLE = 0,
    RW_BOSS_TELEGRAPH,
    RW_BOSS_ACTIVE,
    RW_BOSS_RECOVERY,
    RW_BOSS_SEQUENCE_GAP,
    RW_BOSS_STAGGERED,
    RW_BOSS_DEFEATED
} RwBossMode;

enum {
    RW_EVENT_NONE = 0u,
    RW_EVENT_ATTACK_TELEGRAPH = 1u << 0u,
    RW_EVENT_ATTACK_ACTIVE = 1u << 1u,
    RW_EVENT_ATTACK_RECOVERED = 1u << 2u,
    RW_EVENT_PLAYER_HIT = 1u << 3u,
    RW_EVENT_BOSS_HIT = 1u << 4u,
    RW_EVENT_PERFECT_PARRY = 1u << 5u,
    RW_EVENT_PERFECT_SHIFT = 1u << 6u,
    RW_EVENT_COUNTER = 1u << 7u,
    RW_EVENT_PHASE_CHANGED = 1u << 8u,
    RW_EVENT_RAGE_STARTED = 1u << 9u,
    RW_EVENT_BOSS_DEFEATED = 1u << 10u,
    RW_EVENT_PLAYER_DEFEATED = 1u << 11u,
    RW_EVENT_COMBO = 1u << 12u,
    RW_EVENT_ECHO_TELL = 1u << 13u,
    RW_EVENT_GUARD_BAIT = 1u << 14u
};

typedef struct RwConfig {
    uint32_t tick_rate_hz;
    uint32_t player_max_health;
    uint32_t boss_max_health;
    uint16_t perfect_parry_ticks;
    uint16_t normal_parry_ticks;
    uint16_t perfect_shift_ticks;
    uint16_t counter_window_start_ticks;
    uint16_t counter_window_end_ticks;
    uint16_t input_buffer_ticks;
    uint16_t strike_startup_ticks;
    uint16_t combo_timeout_ticks;
    uint16_t reserved;
} RwConfig;

typedef struct RwInput {
    uint64_t sequence;
    uint64_t submitted_tick;
    uint8_t action;
    uint8_t shift_kind;
    uint8_t pressed;
    uint8_t reserved;
} RwInput;

typedef struct RwState {
    uint64_t tick;
    uint64_t next_input_sequence;
    uint32_t player_health;
    uint32_t player_max_health;
    uint32_t boss_health;
    uint32_t boss_max_health;
    uint32_t attack_cursor;
    uint32_t boss_stagger_ticks;
    uint32_t counter_elapsed_ticks;
    uint32_t player_strike_ticks;
    uint32_t combo_timeout_ticks;
    uint32_t consecutive_hits;
    uint32_t parries_attempted;
    uint32_t parries_successful;
    uint32_t shifts_attempted;
    uint32_t shifts_successful;
    uint32_t counters_landed;
    uint32_t event_mask;
    int32_t player_root_q16[3];
    int32_t boss_root_q16[3];
    int16_t torso_twist_q15;
    int16_t shoulder_dip_q15;
    int16_t head_lean_q15;
    int16_t weight_shift_q15;
    int16_t stance_bias_x_q15;
    int16_t stance_bias_z_q15;
    int16_t adaptive_scale_permille;
    uint16_t telegraph_remaining;
    uint16_t active_remaining;
    uint16_t recovery_remaining;
    uint16_t sequence_gap_remaining;
    uint16_t sequence_step;
    uint16_t sequence_length;
    uint16_t parry_quality;
    uint16_t invulnerability_ticks;
    uint16_t player_combo_count;
    uint16_t player_combo_multiplier_permille;
    uint8_t phase;
    uint8_t boss_mode;
    uint8_t boss_attack;
    uint8_t boss_attack_shape;
    uint8_t parry_armed;
    uint8_t shift_armed;
    uint8_t armed_shift_kind;
    uint8_t counter_available;
    uint8_t rage_active;
    uint8_t echo_afterimage;
    uint8_t empty_guard_active;
    uint8_t defeated;
    uint8_t strike_pending;
    RwInput input_queue[RW_INPUT_BUFFER_CAPACITY];
    uint8_t input_count;
    uint8_t reserved[7];
} RwState;

RwConfig rw_default_config(void);
RwStatus rw_config_validate(const RwConfig *config);
RwStatus rw_init(RwState *state, const RwConfig *config);
RwStatus rw_submit_action(RwState *state, RwAction action, RwShiftKind shift_kind);
RwStatus rw_step(RwState *state, const RwConfig *config);
RwStatus rw_validate_state(const RwState *state);
uint64_t rw_state_hash(const RwState *state);
const char *rw_phase_name(RwPhase phase);
const char *rw_attack_name(RwBossAttack attack);

#ifdef __cplusplus
}
#endif
#endif
