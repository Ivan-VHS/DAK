#ifndef POTREBY_COMBAT_H
#define POTREBY_COMBAT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_ABI_MAJOR 1U
#define POTREBY_ABI_MINOR 0U
#define POTREBY_PLAYER_COUNT 2U
#define POTREBY_MAX_MOVES 8U
#define POTREBY_FIGHTER_ID_CAPACITY 16U
#define POTREBY_TICK_RATE_HZ 60U
#define POTREBY_Q16_ONE INT32_C(65536)

typedef enum PotrebyStatus {
    POTREBY_OK = 0,
    POTREBY_INVALID_ARGUMENT,
    POTREBY_ABI_MISMATCH,
    POTREBY_ROSTER_MISMATCH,
    POTREBY_MATCH_NOT_INITIALIZED,
    POTREBY_MATCH_OVER,
    POTREBY_NUMERIC_OVERFLOW
} PotrebyStatus;

typedef enum PotrebyButton {
    POTREBY_BUTTON_LEFT   = UINT32_C(1) << 0,
    POTREBY_BUTTON_RIGHT  = UINT32_C(1) << 1,
    POTREBY_BUTTON_ATTACK = UINT32_C(1) << 2,
    POTREBY_BUTTON_BLOCK  = UINT32_C(1) << 3
} PotrebyButton;

typedef enum PotrebyAction {
    POTREBY_ACTION_IDLE = 0,
    POTREBY_ACTION_ATTACK,
    POTREBY_ACTION_HITSTUN,
    POTREBY_ACTION_BLOCK
} PotrebyAction;

typedef struct PotrebyMoveDef {
    uint32_t move_id;
    uint32_t startup_frames;
    uint32_t active_frames;
    uint32_t recovery_frames;
    uint32_t damage;
    int32_t hitbox_offset_x_q16;
    int32_t hitbox_offset_y_q16;
    int32_t hitbox_width_q16;
    int32_t hitbox_height_q16;
} PotrebyMoveDef;

typedef struct PotrebyFighterDef {
    char id[POTREBY_FIGHTER_ID_CAPACITY];
    uint32_t max_health;
    uint32_t hitstun_frames;
    int32_t walk_speed_q16;
    int32_t body_width_q16;
    int32_t body_height_q16;
    uint32_t move_count;
    PotrebyMoveDef moves[POTREBY_MAX_MOVES];
} PotrebyFighterDef;

typedef struct PotrebyFighterState {
    int32_t x_q16;
    int32_t y_q16;
    uint32_t health;
    int8_t facing;
    uint8_t action;
    uint16_t reserved;
    uint32_t action_frame;
    uint32_t current_move_index;
    uint32_t hit_registered;
    uint32_t input_mask;
} PotrebyFighterState;

typedef struct PotrebyMatch {
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t initialized;
    uint32_t reserved;
    int32_t stage_width_q16;
    uint64_t tick_index;
    int8_t winner;
    uint8_t reserved_state[7];
    PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT];
    PotrebyFighterState fighters[POTREBY_PLAYER_COUNT];
} PotrebyMatch;

/* Caller owns the match storage. The runtime allocates no memory and uses integer math only. */
PotrebyStatus potreby_match_init(
    PotrebyMatch *match,
    const PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT],
    uint32_t stage_width_px
);

PotrebyStatus potreby_match_set_input(
    PotrebyMatch *match,
    uint32_t player_index,
    uint32_t button_mask
);

/* Advance exactly one simulation tick. The fixed rate is always 60 Hz. */
PotrebyStatus potreby_match_step(PotrebyMatch *match);

const PotrebyFighterState *potreby_match_fighter(
    const PotrebyMatch *match,
    uint32_t player_index
);

PotrebyStatus potreby_match_digest(const PotrebyMatch *match, uint64_t *digest_out);
const char *potreby_status_name(PotrebyStatus status);

#ifdef __cplusplus
}
#endif

#endif
