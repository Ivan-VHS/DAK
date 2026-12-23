#ifndef POTREBY_HYR_AI_H
#define POTREBY_HYR_AI_H
#include <stdint.h>
#include "potreby/combat.h"
#ifdef __cplusplus
extern "C" {
#endif
#define POTREBY_HYR_AI_ABI_VERSION 1U
#define POTREBY_HYR_Q16_PER_PIXEL 1024
#define POTREBY_HYR_AI_BUTTON_MASK 63U
typedef enum PotrebyHyrAiStatus {
    POTREBY_HYR_AI_OK = 0, POTREBY_HYR_AI_INVALID_ARGUMENT,
    POTREBY_HYR_AI_MATCH_FINISHED, POTREBY_HYR_AI_DUPLICATE_STEP,
    POTREBY_HYR_AI_STALE_STEP, POTREBY_HYR_AI_STALE_MATCH,
    POTREBY_HYR_AI_POLICY_ERROR, POTREBY_HYR_AI_INPUT_REJECTED
} PotrebyHyrAiStatus;
typedef enum PotrebyHyrAiStyle {
    POTREBY_HYR_AI_STYLE_AGGRESSOR = 0, POTREBY_HYR_AI_STYLE_DUELIST,
    POTREBY_HYR_AI_STYLE_BREAKER, POTREBY_HYR_AI_STYLE_COUNT
} PotrebyHyrAiStyle;
typedef enum PotrebyHyrAiAction {
    POTREBY_HYR_AI_ACTION_WAIT = 0, POTREBY_HYR_AI_ACTION_APPROACH,
    POTREBY_HYR_AI_ACTION_STRAFE_LEFT, POTREBY_HYR_AI_ACTION_STRAFE_RIGHT,
    POTREBY_HYR_AI_ACTION_BACKSTEP, POTREBY_HYR_AI_ACTION_SLIDE,
    POTREBY_HYR_AI_ACTION_DODGE_LEFT, POTREBY_HYR_AI_ACTION_DODGE_RIGHT,
    POTREBY_HYR_AI_ACTION_BLOCK, POTREBY_HYR_AI_ACTION_FEINT,
    POTREBY_HYR_AI_ACTION_ATTACK_LIGHT, POTREBY_HYR_AI_ACTION_ATTACK_HEAVY,
    POTREBY_HYR_AI_ACTION_ABILITY, POTREBY_HYR_AI_ACTION_COUNT
} PotrebyHyrAiAction;
typedef enum PotrebyHyrAiReason {
    POTREBY_HYR_AI_REASON_NO_THREAT = 0, POTREBY_HYR_AI_REASON_EVADE_TELEGRAPH,
    POTREBY_HYR_AI_REASON_COUNTER_RECOVERY, POTREBY_HYR_AI_REASON_CLOSE_DISTANCE,
    POTREBY_HYR_AI_REASON_RESOURCE_PRESERVATION, POTREBY_HYR_AI_REASON_ANTI_REPEAT,
    POTREBY_HYR_AI_REASON_ALLY_CLEARANCE, POTREBY_HYR_AI_REASON_NO_LINE_OF_SIGHT,
    POTREBY_HYR_AI_REASON_DEFEATED, POTREBY_HYR_AI_REASON_NO_SAFE_ACTION,
    POTREBY_HYR_AI_REASON_COUNT
} PotrebyHyrAiReason;
typedef struct PotrebyHyrAiMemory {
    uint8_t repeated_backstep, repeated_dodge_left, repeated_dodge_right;
    uint8_t repeated_block, repeated_attack, last_observed_move;
} PotrebyHyrAiMemory;
typedef struct PotrebyHyrAiAgent {
    PotrebyHyrAiMemory memory;
    uint64_t world_generation, last_decision_step;
    uint8_t player_index, style, initialized, has_decision;
} PotrebyHyrAiAgent;
typedef struct PotrebyHyrAiDecision {
    uint16_t buttons, utility_score, confidence_permille, reserved;
    PotrebyHyrAiAction action;
    PotrebyHyrAiReason reason;
    int32_t distance_q16;
    uint64_t evaluated_step;
    PotrebyStatus input_status;
} PotrebyHyrAiDecision;
PotrebyHyrAiStatus potreby_hyr_ai_init(PotrebyHyrAiAgent*, uint8_t, PotrebyHyrAiStyle);
PotrebyHyrAiStatus potreby_hyr_ai_reset(PotrebyHyrAiAgent*, uint64_t);
PotrebyHyrAiStatus potreby_hyr_ai_decide(const PotrebyMatch*, PotrebyHyrAiAgent*, PotrebyHyrAiDecision*);
PotrebyHyrAiStatus potreby_hyr_ai_submit(PotrebyMatch*, PotrebyHyrAiAgent*, uint64_t, PotrebyHyrAiDecision*);
const char *potreby_hyr_ai_status_name(PotrebyHyrAiStatus);
#ifdef __cplusplus
}
#endif
#endif
