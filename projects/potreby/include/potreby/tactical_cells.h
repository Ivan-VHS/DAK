#ifndef POTREBY_TACTICAL_CELLS_H
#define POTREBY_TACTICAL_CELLS_H

#include <stdint.h>

#include "potreby/combat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_TACTICAL_ABI_MAJOR 1U
#define POTREBY_TACTICAL_ABI_MINOR 0U
#define POTREBY_TACTICAL_CELL_COUNT 8U
#define POTREBY_TACTICAL_BEATS_PER_CELL 15U
#define POTREBY_TACTICAL_MIN_CELL_FRAMES 300U
#define POTREBY_TACTICAL_MAX_CELL_FRAMES 900U
#define POTREBY_TACTICAL_MIN_ROUND_FRAMES 2400U
#define POTREBY_TACTICAL_MAX_ROUND_FRAMES (POTREBY_MAX_ROUND_SECONDS * POTREBY_FRAME_RATE_HZ)

typedef enum PotrebyTacticalAction {
    POTREBY_TACTICAL_HAND = 0,
    POTREBY_TACTICAL_LEG = 1,
    POTREBY_TACTICAL_DEFEND = 2
} PotrebyTacticalAction;

typedef enum PotrebyTacticalCombo {
    POTREBY_TACTICAL_COMBO_NONE = 0,
    POTREBY_TACTICAL_COMBO_HAND_LEG_HAND = 1,
    POTREBY_TACTICAL_COMBO_LEG_HAND_LEG = 2,
    POTREBY_TACTICAL_COMBO_DEFEND_HAND_LEG = 3,
    POTREBY_TACTICAL_COMBO_HAND_HAND_HAND = 4
} PotrebyTacticalCombo;

typedef enum PotrebyTacticalStatus {
    POTREBY_TACTICAL_OK = 0,
    POTREBY_TACTICAL_INVALID_ARGUMENT,
    POTREBY_TACTICAL_ROUND_FINISHED,
    POTREBY_TACTICAL_PLAN_COMPLETE,
    POTREBY_TACTICAL_STALE_TICK,
    POTREBY_TACTICAL_INPUT_REJECTED
} PotrebyTacticalStatus;

typedef struct PotrebyTacticalPlan {
    uint8_t actions[POTREBY_TACTICAL_CELL_COUNT];
} PotrebyTacticalPlan;

typedef struct PotrebyTacticalSchedule {
    uint64_t seed;
    uint32_t round_frames;
    uint32_t total_frames;
    uint16_t cell_frames[POTREBY_TACTICAL_CELL_COUNT];
} PotrebyTacticalSchedule;

typedef struct PotrebyTacticalLocation {
    uint32_t cell_elapsed_frames;
    uint16_t cell_remaining_frames;
    uint16_t beat_frame;
    uint8_t cell_index;
    uint8_t beat_index;
} PotrebyTacticalLocation;

typedef struct PotrebyTacticalDirector {
    PotrebyTacticalPlan plans[POTREBY_FIGHTER_COUNT];
    PotrebyTacticalSchedule schedule;
    uint64_t next_step_index;
    uint16_t last_input_buttons[POTREBY_FIGHTER_COUNT];
    uint64_t last_input_sequence[POTREBY_FIGHTER_COUNT];
    uint8_t initialized;
    uint8_t last_step_submitted;
    uint8_t reserved[2];
} PotrebyTacticalDirector;

PotrebyTacticalStatus potreby_tactical_plan_validate(const PotrebyTacticalPlan *plan);
PotrebyTacticalStatus potreby_tactical_schedule_build(
    uint64_t seed,
    uint32_t round_frames,
    PotrebyTacticalSchedule *schedule_out
);
PotrebyTacticalStatus potreby_tactical_schedule_validate(
    const PotrebyTacticalSchedule *schedule
);
PotrebyTacticalStatus potreby_tactical_locate(
    const PotrebyTacticalSchedule *schedule,
    uint32_t round_frame,
    PotrebyTacticalLocation *location_out
);
PotrebyTacticalStatus potreby_tactical_combo_match(
    const PotrebyTacticalPlan *plan,
    uint8_t cell_index,
    uint16_t confirmed_combo_hits,
    uint16_t combo_timer_frames,
    PotrebyTacticalCombo *combo_out
);
PotrebyTacticalStatus potreby_tactical_director_init(
    PotrebyTacticalDirector *director,
    const PotrebyMatch *match,
    const PotrebyTacticalPlan plans[POTREBY_FIGHTER_COUNT],
    uint64_t seed
);
/* Call once before each potreby_match_step(). It submits only normal input masks. */
PotrebyTacticalStatus potreby_tactical_director_step(
    PotrebyTacticalDirector *director,
    PotrebyMatch *match
);
const char *potreby_tactical_status_name(PotrebyTacticalStatus status);

#ifdef __cplusplus
}
#endif

#endif
