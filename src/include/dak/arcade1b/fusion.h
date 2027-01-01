#ifndef DAK_ARCADE1B_FUSION_H
#define DAK_ARCADE1B_FUSION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_FUSION_ABI_VERSION 2U
#define DAK_FUSION_TICK_HZ 60U
#define DAK_FUSION_FULL_TURN 65536U
#define DAK_FUSION_MAX_PULSE_CHAIN 8U

typedef enum DakFusionGameKind {
    DAK_FUSION_AETHER_RELAY = 1,
    DAK_FUSION_RIFT_WARDEN = 2
} DakFusionGameKind;

typedef enum DakFusionOutcome {
    DAK_FUSION_RUNNING = 0,
    DAK_FUSION_WON = 1,
    DAK_FUSION_LOST = 2
} DakFusionOutcome;

typedef enum DakFusionBossStage {
    DAK_FUSION_BOSS_STAGE_GRAVITY = 0,
    DAK_FUSION_BOSS_STAGE_RUPTURE = 1,
    DAK_FUSION_BOSS_STAGE_PHASE_HUNT = 2
} DakFusionBossStage;

typedef enum DakFusionBossAttack {
    DAK_FUSION_BOSS_ATTACK_NONE = 0,
    DAK_FUSION_BOSS_ATTACK_OUTER_SWEEP = 1,
    DAK_FUSION_BOSS_ATTACK_INNER_RUPTURE = 2,
    DAK_FUSION_BOSS_ATTACK_PHASE_HUNT = 3
} DakFusionBossAttack;

typedef enum DakFusionResult {
    DAK_FUSION_OK = 0,
    DAK_FUSION_INVALID_ARGUMENT = 1,
    DAK_FUSION_ABI_MISMATCH = 2,
    DAK_FUSION_GAME_OVER = 3,
    DAK_FUSION_NUMERIC_OVERFLOW = 4
} DakFusionResult;

/*
 * One physical action drives the entire simulation. A press is an edge;
 * held remains set while the key or primary pointer button stays down.
 * dt_ticks must be exactly one: wall-clock accumulation belongs to the host.
 *
 * RIFT WARDEN exposes deterministic boss-stage, attack-kind, warning-countdown,
 * impact-flash, exposed-core and target-sector state. The presentation host
 * renders these values but never schedules attacks or decides hit outcomes.
 */
typedef struct DakFusionInput {
    uint32_t pressed;
    uint32_t held;
    uint32_t dt_ticks;
    uint32_t reserved;
} DakFusionInput;

typedef struct DakFusionState {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t game_kind;
    uint32_t outcome;
    uint64_t seed;
    uint64_t tick_index;
    uint64_t score;
    uint32_t hull;
    uint32_t heat;
    uint32_t charge;
    uint32_t hold_ticks;
    uint32_t was_held;
    uint32_t phase_layer;
    uint32_t ghost_ticks;
    uint32_t ghost_cooldown;
    uint32_t shield_ticks;
    uint32_t pulse_chain;
    uint32_t pulse_misses;
    uint32_t combo;
    uint32_t cargo_collected;
    uint32_t cargo_carried;
    uint32_t cargo_delivered;
    uint32_t boss_hp;
    uint32_t boss_phase;
    uint32_t sector;
    uint32_t reserved;
    int32_t orbit_angle_q16;
    int32_t orbit_speed_q16;
    int32_t orbit_radius_q16;
    uint64_t last_hit_tick;
    /* Deterministic RIFT WARDEN arena-boss encounter state (ABI v2). */
    uint32_t boss_stage;
    uint32_t boss_attack_kind;
    uint32_t boss_telegraph_ticks;
    uint32_t boss_attack_active_ticks;
    uint32_t boss_vulnerable_ticks;
    uint32_t boss_attack_angle_q16;
} DakFusionState;

const char *dak_fusion_result_name(DakFusionResult result);
DakFusionResult dak_fusion_state_init(
    DakFusionState *state,
    DakFusionGameKind game_kind,
    uint64_t seed
);
DakFusionResult dak_fusion_step(
    DakFusionState *state,
    const DakFusionInput *input
);
DakFusionResult dak_fusion_state_digest(
    const DakFusionState *state,
    uint64_t *digest_out
);

#ifdef __cplusplus
}
#endif

#endif
