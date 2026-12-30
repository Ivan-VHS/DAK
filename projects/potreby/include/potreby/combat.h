#ifndef POTREBY_COMBAT_H
#define POTREBY_COMBAT_H

#include <stddef.h>
#include <stdint.h>

#include "dak/game/engine.h"

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_ABI_MAJOR 1U
#define POTREBY_ABI_MINOR 2U
#define POTREBY_FRAME_RATE_HZ 60U
#define POTREBY_INPUT_BUFFER_CAPACITY 8U
#define POTREBY_INPUT_BUFFER_WINDOW_FRAMES 8U
#define POTREBY_MAX_ARENA_WIDTH_PX 16384U
#define POTREBY_MIN_ARENA_WIDTH_PX 256U
#define POTREBY_DEFAULT_ROUND_SECONDS 99U
#define POTREBY_MAX_ROUND_SECONDS 999U
#define POTREBY_MAX_HEALTH 10000U
#define POTREBY_MAX_STUN_FRAMES 600U
#define POTREBY_MAX_STARTUP_FRAMES 120U
#define POTREBY_MAX_ACTIVE_FRAMES 60U
#define POTREBY_MAX_RECOVERY_FRAMES 180U
#define POTREBY_FIGHTER_COUNT 2U /* fighters participating in one match */
#define POTREBY_ROSTER_COUNT 15U /* selectable canonical roster */
#define POTREBY_MOVE_COUNT 3U
#define POTREBY_MATCH_MAGIC UINT32_C(0x50545259)
#define POTREBY_INTERPOLATION_ONE UINT32_C(65536)
#define POTREBY_DEFAULT_SEED UINT64_C(0x504F545245425931)
#define POTREBY_JUMP_INITIAL_VELOCITY_PX_PER_FRAME 18
#define POTREBY_JUMP_GRAVITY_PX_PER_FRAME 2

typedef enum PotrebyStatus {
    POTREBY_OK = 0,
    POTREBY_INVALID_ARGUMENT,
    POTREBY_INVALID_DEFINITION,
    POTREBY_STALE_SEQUENCE,
    POTREBY_INPUT_BUFFER_FULL,
    POTREBY_MATCH_FINISHED,
    POTREBY_ROUND_NOT_FINISHED,
    POTREBY_RENDER_SYNC_FAILED
} PotrebyStatus;

typedef enum PotrebyButton {
    POTREBY_BUTTON_LEFT = UINT32_C(1) << 0,
    POTREBY_BUTTON_RIGHT = UINT32_C(1) << 1,
    POTREBY_BUTTON_LIGHT = UINT32_C(1) << 2,
    POTREBY_BUTTON_HEAVY = UINT32_C(1) << 3,
    POTREBY_BUTTON_SPECIAL = UINT32_C(1) << 4,
    POTREBY_BUTTON_GUARD = UINT32_C(1) << 5,
    POTREBY_BUTTON_JUMP = UINT32_C(1) << 6
} PotrebyButton;

typedef enum PotrebyMoveKind {
    POTREBY_MOVE_LIGHT = 0,
    POTREBY_MOVE_HEAVY = 1,
    POTREBY_MOVE_SPECIAL = 2
} PotrebyMoveKind;

typedef enum PotrebyFighterState {
    POTREBY_STATE_IDLE = 0,
    POTREBY_STATE_STARTUP,
    POTREBY_STATE_ACTIVE,
    POTREBY_STATE_RECOVERY,
    POTREBY_STATE_HITSTUN,
    POTREBY_STATE_BLOCKSTUN,
    POTREBY_STATE_KO
} PotrebyFighterState;

typedef enum PotrebyRoundState {
    POTREBY_ROUND_FIGHTING = 0,
    POTREBY_ROUND_OVER,
    POTREBY_MATCH_OVER
} PotrebyRoundState;

typedef enum PotrebyRoundResult {
    POTREBY_RESULT_NONE = 0,
    POTREBY_RESULT_PLAYER_ONE,
    POTREBY_RESULT_PLAYER_TWO,
    POTREBY_RESULT_DRAW
} PotrebyRoundResult;

typedef struct PotrebyRect {
    int16_t x;
    int16_t y;
    int16_t width;
    int16_t height;
} PotrebyRect;

typedef struct PotrebyMoveDefinition {
    uint16_t startup_frames;
    uint16_t active_frames;
    uint16_t recovery_frames;
    uint16_t damage;
    uint16_t hitstun_frames;
    uint16_t blockstun_frames;
    uint16_t hitstop_frames;
    uint8_t chip_percent;
    uint8_t reserved;
    int16_t pushback_px;
    PotrebyRect hitbox;
} PotrebyMoveDefinition;

typedef struct PotrebyFighterDefinition {
    const char *id;
    const char *display_name;
    uint16_t max_health;
    uint16_t walk_speed_px_per_frame;
    uint32_t accent_argb;
    PotrebyRect hurtbox;
    PotrebyRect pushbox;
    PotrebyMoveDefinition moves[POTREBY_MOVE_COUNT];
} PotrebyFighterDefinition;

typedef struct PotrebyBufferedMove {
    uint64_t frame_index;
    uint64_t sequence;
    uint8_t move_kind;
    uint8_t reserved[7];
} PotrebyBufferedMove;

typedef struct PotrebyFighter {
    const PotrebyFighterDefinition *definition;
    int32_t x_px;
    int32_t previous_x_px;
    int32_t y_px; /* positive values lift the fighter above the floor */
    int32_t previous_y_px;
    int16_t vertical_velocity_px_per_frame;
    uint8_t grounded;
    uint8_t jump_requested;
    int16_t facing;
    uint16_t health;
    PotrebyFighterState state;
    uint16_t state_frames;
    uint16_t stun_frames;
    uint16_t current_move;
    uint8_t has_hit;
    uint8_t just_entered_state;
    uint16_t held_buttons;
    uint16_t previous_buttons;
    uint64_t last_input_sequence;
    uint16_t combo_hits;
    uint16_t combo_timer_frames;
    PotrebyBufferedMove input_buffer[POTREBY_INPUT_BUFFER_CAPACITY];
    uint8_t input_head;
    uint8_t input_count;
} PotrebyFighter;

typedef struct PotrebyMatch {
    uint32_t magic;
    uint64_t frame_index;
    uint64_t step_index;
    uint64_t seed;
    uint64_t rng_state;
    uint32_t round_frame;
    uint32_t round_duration_frames;
    uint32_t timer_frames;
    uint16_t round_index;
    uint16_t arena_width_px;
    uint8_t rounds_to_win;
    uint8_t round_wins[POTREBY_FIGHTER_COUNT];
    uint8_t hitstop_remaining;
    PotrebyRoundState state;
    PotrebyRoundResult result;
    PotrebyFighter fighters[POTREBY_FIGHTER_COUNT];
} PotrebyMatch;

typedef struct PotrebyFighterSnapshot {
    const char *fighter_id;
    const char *display_name;
    int32_t x_px;
    int32_t previous_x_px;
    int32_t y_px;
    int32_t previous_y_px;
    int16_t facing;
    uint16_t health;
    uint16_t max_health;
    PotrebyFighterState state;
    uint16_t state_frames;
    uint16_t current_move;
    uint8_t is_guarding;
    uint8_t is_moving;
    uint16_t combo_hits;
    PotrebyRect hurtbox;
    PotrebyRect pushbox;
    PotrebyRect hitbox;
    uint8_t has_active_hitbox;
} PotrebyFighterSnapshot;

typedef struct PotrebyMatchSnapshot {
    uint64_t frame_index;
    uint32_t round_frame;
    uint32_t round_duration_frames;
    uint32_t timer_frames;
    uint16_t round_index;
    uint8_t round_wins[POTREBY_FIGHTER_COUNT];
    PotrebyRoundState state;
    PotrebyRoundResult result;
    PotrebyFighterSnapshot fighters[POTREBY_FIGHTER_COUNT];
} PotrebyMatchSnapshot;

size_t potreby_fighter_count(void);
const PotrebyFighterDefinition *potreby_fighter_at(size_t index);
const PotrebyFighterDefinition *potreby_fighter_find(const char *fighter_id);
PotrebyStatus potreby_fighter_definition_validate(const PotrebyFighterDefinition *definition);
PotrebyStatus potreby_match_init(
    PotrebyMatch *match,
    const char *player_one_fighter_id,
    const char *player_two_fighter_id,
    uint16_t arena_width_px,
    uint16_t round_seconds
);
PotrebyStatus potreby_match_init_seeded(
    PotrebyMatch *match,
    const char *player_one_fighter_id,
    const char *player_two_fighter_id,
    uint16_t arena_width_px,
    uint16_t round_seconds,
    uint64_t seed
);
uint32_t potreby_match_random_u32(PotrebyMatch *match);
PotrebyStatus potreby_match_submit_input(
    PotrebyMatch *match,
    uint8_t player_index,
    uint64_t sequence,
    uint16_t buttons
);
PotrebyStatus potreby_match_step(PotrebyMatch *match);
PotrebyStatus potreby_match_next_round(PotrebyMatch *match);
PotrebyStatus potreby_match_snapshot(const PotrebyMatch *match, PotrebyMatchSnapshot *snapshot_out);
PotrebyStatus potreby_match_publish_render_snapshot(
    const PotrebyMatch *match,
    DakGameWorld *render_world,
    const DakGameEntity render_entities[POTREBY_FIGHTER_COUNT],
    const uint64_t sprite_asset_ids[POTREBY_FIGHTER_COUNT]
);
PotrebyStatus potreby_match_interpolated_x_q16(
    const PotrebyMatchSnapshot *snapshot,
    uint8_t fighter_index,
    uint32_t alpha_q16,
    int32_t *x_q16_out
);
PotrebyStatus potreby_match_interpolated_y_q16(
    const PotrebyMatchSnapshot *snapshot,
    uint8_t fighter_index,
    uint32_t alpha_q16,
    int32_t *y_q16_out
);
uint64_t potreby_match_state_digest(const PotrebyMatch *match);
const char *potreby_status_name(PotrebyStatus status);
const char *potreby_fighter_state_name(PotrebyFighterState state);

#ifdef __cplusplus
}
#endif

#endif
