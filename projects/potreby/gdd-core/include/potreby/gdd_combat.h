#ifndef POTREBY_GDD_COMBAT_H
#define POTREBY_GDD_COMBAT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define POTREBY_GDD_PROFILE_VERSION_MAJOR 1U
#define POTREBY_GDD_PROFILE_VERSION_MINOR 0U
#define POTREBY_GDD_STANDARD_QUEUE_SIZE 8U
#define POTREBY_GDD_EXTENDED_QUEUE_SIZE 10U
#define POTREBY_GDD_MAX_ROUNDS 10U
#define POTREBY_GDD_BASE_HP 1000
#define POTREBY_GDD_P_DAMAGE 45U
#define POTREBY_GDD_K_DAMAGE 75U
#define POTREBY_GDD_PERFECT_PARRY_SLOWMO_MS 350U
#define POTREBY_GDD_CRITICAL_CLASH_SLOWMO_MS 500U

typedef enum PotrebyGddStatus {
    POTREBY_GDD_OK = 0,
    POTREBY_GDD_INVALID_ARGUMENT,
    POTREBY_GDD_INVALID_ACTION,
    POTREBY_GDD_INVALID_STATE
} PotrebyGddStatus;
typedef enum PotrebyGddAction {
    POTREBY_GDD_ACTION_P = 0,
    POTREBY_GDD_ACTION_K = 1,
    POTREBY_GDD_ACTION_G = 2
} PotrebyGddAction;
typedef enum PotrebyGddMobility {
    POTREBY_GDD_MOBILITY_GROUNDED = 0,
    POTREBY_GDD_MOBILITY_SHORT_DODGE,
    POTREBY_GDD_MOBILITY_SIDE_ROLL,
    POTREBY_GDD_MOBILITY_HIGH_JUMP,
    POTREBY_GDD_MOBILITY_REBOUND
} PotrebyGddMobility;
typedef enum PotrebyGddOutcome {
    POTREBY_GDD_OUTCOME_NONE = 0,
    POTREBY_GDD_OUTCOME_DOUBLE_GUARD,
    POTREBY_GDD_OUTCOME_P1_BLOCKED,
    POTREBY_GDD_OUTCOME_P2_BLOCKED,
    POTREBY_GDD_OUTCOME_CLASH,
    POTREBY_GDD_OUTCOME_P1_HIT,
    POTREBY_GDD_OUTCOME_P2_HIT,
    POTREBY_GDD_OUTCOME_P1_EVADED,
    POTREBY_GDD_OUTCOME_P2_EVADED
} PotrebyGddOutcome;
typedef enum PotrebyGddMatchResult {
    POTREBY_GDD_MATCH_RUNNING = 0,
    POTREBY_GDD_MATCH_P1_WIN,
    POTREBY_GDD_MATCH_P2_WIN,
    POTREBY_GDD_MATCH_DRAW
} PotrebyGddMatchResult;
enum {
    POTREBY_GDD_FLAG_P1_PERFECT_PARRY = 1U << 0,
    POTREBY_GDD_FLAG_P2_PERFECT_PARRY = 1U << 1,
    POTREBY_GDD_FLAG_CRITICAL_CLASH = 1U << 2,
    POTREBY_GDD_FLAG_SHOCKWAVE = 1U << 3,
    POTREBY_GDD_FLAG_P1_COUNTER = 1U << 4,
    POTREBY_GDD_FLAG_P2_COUNTER = 1U << 5,
    POTREBY_GDD_FLAG_P1_SIDE_ROLL = 1U << 6,
    POTREBY_GDD_FLAG_P2_SIDE_ROLL = 1U << 7,
    POTREBY_GDD_FLAG_P1_GUARD_BREAK = 1U << 8,
    POTREBY_GDD_FLAG_P2_GUARD_BREAK = 1U << 9
};
typedef struct PotrebyGddFighter {
    int32_t hp;
    uint16_t inertia_permille;
    uint16_t guard_strength_permille;
    uint16_t next_priority_bonus;
    uint8_t last_action;
    uint8_t same_action_streak;
    uint8_t idle_streak;
    uint8_t static_warning;
    uint8_t guard_broken;
    uint8_t in_flow;
    uint8_t combo_hits;
    uint8_t history[3];
    uint8_t history_count;
    uint8_t previous_clash;
    uint8_t mobility;
} PotrebyGddFighter;
typedef struct PotrebyGddContext {
    uint8_t round_number;
    uint8_t queue_length;
    uint8_t slot_index;
    uint8_t p1_attack_is_low;
    uint8_t p2_attack_is_low;
    uint8_t p1_is_counter;
    uint8_t p2_is_counter;
    uint16_t distance_units;
} PotrebyGddContext;
typedef struct PotrebyGddCellResult {
    uint32_t flags;
    uint32_t damage_to_p1;
    uint32_t damage_to_p2;
    uint16_t slowmo_ms;
    uint8_t hitstop_frames;
    uint8_t p1_skip_next_slot;
    uint8_t p2_skip_next_slot;
    uint16_t p1_animation_speed_permille;
    uint16_t p2_animation_speed_permille;
    uint8_t outcome;
} PotrebyGddCellResult;

void potreby_gdd_fighter_init(PotrebyGddFighter *fighter);
void potreby_gdd_fighter_begin_round(PotrebyGddFighter *fighter);
PotrebyGddStatus potreby_gdd_fighter_register_idle(PotrebyGddFighter *fighter);
PotrebyGddStatus potreby_gdd_validate_queue(const uint8_t *actions, uint32_t count, uint8_t extended_mode);
PotrebyGddStatus potreby_gdd_resolve_cell(
    PotrebyGddFighter *p1, PotrebyGddFighter *p2,
    uint8_t p1_action, uint8_t p2_action,
    const PotrebyGddContext *context, PotrebyGddCellResult *result_out);
PotrebyGddStatus potreby_gdd_match_result(
    int32_t p1_hp, int32_t p2_hp, uint32_t round_number,
    uint8_t *match_over_out, uint8_t *match_result_out);
const char *potreby_gdd_status_name(PotrebyGddStatus status);
#ifdef __cplusplus
}
#endif
#endif
