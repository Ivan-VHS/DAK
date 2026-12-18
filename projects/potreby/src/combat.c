#include "potreby/combat.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

#define POTREBY_ALLOWED_BUTTONS ((uint32_t)(POTREBY_BUTTON_LEFT | POTREBY_BUTTON_RIGHT | POTREBY_BUTTON_ATTACK | POTREBY_BUTTON_BLOCK))
#define POTREBY_MAX_STAGE_WIDTH_PX UINT32_C(30000)
#define POTREBY_MAX_MOVE_FRAMES UINT32_C(600)

static int match_valid(const PotrebyMatch *match)
{
    return match != NULL
        && match->initialized == 1U
        && match->abi_major == POTREBY_ABI_MAJOR
        && match->abi_minor <= POTREBY_ABI_MINOR
        && match->stage_width_q16 > 0;
}

static int move_valid(const PotrebyMoveDef *move, uint32_t max_health)
{
    uint64_t total_frames;

    if (move->move_id == 0U
        || move->startup_frames > POTREBY_MAX_MOVE_FRAMES
        || move->active_frames == 0U
        || move->active_frames > POTREBY_MAX_MOVE_FRAMES
        || move->recovery_frames > POTREBY_MAX_MOVE_FRAMES
        || move->damage == 0U
        || move->damage > max_health
        || move->hitbox_offset_x_q16 < 0
        || move->hitbox_offset_y_q16 < 0
        || move->hitbox_width_q16 <= 0
        || move->hitbox_height_q16 <= 0) {
        return 0;
    }

    total_frames = (uint64_t)move->startup_frames
        + (uint64_t)move->active_frames
        + (uint64_t)move->recovery_frames;
    return total_frames <= (uint64_t)POTREBY_MAX_MOVE_FRAMES * UINT64_C(3);
}

static int definition_valid(const PotrebyFighterDef *definition)
{
    uint32_t index;

    if (definition == NULL
        || memchr(definition->id, '\0', sizeof(definition->id)) == NULL
        || definition->max_health == 0U
        || definition->max_health > UINT32_C(65535)
        || definition->hitstun_frames == 0U
        || definition->hitstun_frames > POTREBY_MAX_MOVE_FRAMES
        || definition->walk_speed_q16 <= 0
        || definition->body_width_q16 <= 0
        || definition->body_height_q16 <= 0
        || definition->move_count == 0U
        || definition->move_count > POTREBY_MAX_MOVES) {
        return 0;
    }

    for (index = 0U; index < definition->move_count; ++index) {
        if (!move_valid(&definition->moves[index], definition->max_health)) {
            return 0;
        }
    }
    return 1;
}

static uint64_t hash_byte(uint64_t hash, uint8_t value)
{
    hash ^= (uint64_t)value;
    return hash * UINT64_C(1099511628211);
}

static uint64_t hash_u32(uint64_t hash, uint32_t value)
{
    uint32_t shift;
    for (shift = 0U; shift < 32U; shift += 8U) {
        hash = hash_byte(hash, (uint8_t)((value >> shift) & UINT32_C(0xff)));
    }
    return hash;
}

static uint64_t hash_u64(uint64_t hash, uint64_t value)
{
    uint32_t shift;
    for (shift = 0U; shift < 64U; shift += 8U) {
        hash = hash_byte(hash, (uint8_t)((value >> shift) & UINT64_C(0xff)));
    }
    return hash;
}

static uint64_t hash_i32(uint64_t hash, int32_t value)
{
    return hash_u32(hash, (uint32_t)value);
}

static uint64_t hash_definition(uint64_t hash, const PotrebyFighterDef *definition)
{
    uint32_t index;
    size_t byte_index;

    for (byte_index = 0U; byte_index < sizeof(definition->id); ++byte_index) {
        hash = hash_byte(hash, (uint8_t)definition->id[byte_index]);
    }
    hash = hash_u32(hash, definition->max_health);
    hash = hash_u32(hash, definition->hitstun_frames);
    hash = hash_i32(hash, definition->walk_speed_q16);
    hash = hash_i32(hash, definition->body_width_q16);
    hash = hash_i32(hash, definition->body_height_q16);
    hash = hash_u32(hash, definition->move_count);

    for (index = 0U; index < definition->move_count; ++index) {
        const PotrebyMoveDef *move = &definition->moves[index];
        hash = hash_u32(hash, move->move_id);
        hash = hash_u32(hash, move->startup_frames);
        hash = hash_u32(hash, move->active_frames);
        hash = hash_u32(hash, move->recovery_frames);
        hash = hash_u32(hash, move->damage);
        hash = hash_i32(hash, move->hitbox_offset_x_q16);
        hash = hash_i32(hash, move->hitbox_offset_y_q16);
        hash = hash_i32(hash, move->hitbox_width_q16);
        hash = hash_i32(hash, move->hitbox_height_q16);
    }
    return hash;
}

PotrebyStatus potreby_match_init(
    PotrebyMatch *match,
    const PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT],
    uint32_t stage_width_px
)
{
    uint64_t stage_width_q16;

    if (match == NULL || definitions == NULL
        || stage_width_px < UINT32_C(320)
        || stage_width_px > POTREBY_MAX_STAGE_WIDTH_PX) {
        return POTREBY_INVALID_ARGUMENT;
    }
    memset(match, 0, sizeof(*match));

    if (!definition_valid(&definitions[0]) || !definition_valid(&definitions[1])) {
        return POTREBY_INVALID_ARGUMENT;
    }
    if (strcmp(definitions[0].id, "ivan") != 0
        || strcmp(definitions[1].id, "mora") != 0) {
        return POTREBY_ROSTER_MISMATCH;
    }

    stage_width_q16 = (uint64_t)stage_width_px * (uint64_t)POTREBY_Q16_ONE;
    if (stage_width_q16 > (uint64_t)INT32_MAX) {
        return POTREBY_NUMERIC_OVERFLOW;
    }

    match->abi_major = POTREBY_ABI_MAJOR;
    match->abi_minor = POTREBY_ABI_MINOR;
    match->stage_width_q16 = (int32_t)stage_width_q16;
    match->winner = -1;
    match->definitions[0] = definitions[0];
    match->definitions[1] = definitions[1];

    match->fighters[0].x_q16 = match->stage_width_q16 / 4;
    match->fighters[1].x_q16 = (match->stage_width_q16 / 4) * 3;
    match->fighters[0].health = definitions[0].max_health;
    match->fighters[1].health = definitions[1].max_health;
    match->fighters[0].facing = 1;
    match->fighters[1].facing = -1;
    match->fighters[0].action = (uint8_t)POTREBY_ACTION_IDLE;
    match->fighters[1].action = (uint8_t)POTREBY_ACTION_IDLE;
    match->initialized = 1U;
    return POTREBY_OK;
}

PotrebyStatus potreby_match_set_input(
    PotrebyMatch *match,
    uint32_t player_index,
    uint32_t button_mask
)
{
    if (!match_valid(match)) return POTREBY_MATCH_NOT_INITIALIZED;
    if (player_index >= POTREBY_PLAYER_COUNT
        || (button_mask & ~POTREBY_ALLOWED_BUTTONS) != 0U) {
        return POTREBY_INVALID_ARGUMENT;
    }
    match->fighters[player_index].input_mask = button_mask;
    return POTREBY_OK;
}

static void move_fighter(PotrebyMatch *match, uint32_t player_index)
{
    PotrebyFighterState *state = &match->fighters[player_index];
    const PotrebyFighterDef *definition = &match->definitions[player_index];
    const uint32_t left = state->input_mask & POTREBY_BUTTON_LEFT;
    const uint32_t right = state->input_mask & POTREBY_BUTTON_RIGHT;
    const int64_t half_width = (int64_t)definition->body_width_q16 / INT64_C(2);
    const int64_t minimum = half_width;
    const int64_t maximum = (int64_t)match->stage_width_q16 - half_width;
    int64_t next_x = (int64_t)state->x_q16;

    if (left != 0U && right == 0U) {
        next_x -= (int64_t)definition->walk_speed_q16;
    } else if (right != 0U && left == 0U) {
        next_x += (int64_t)definition->walk_speed_q16;
    }

    if (next_x < minimum) next_x = minimum;
    if (next_x > maximum) next_x = maximum;
    state->x_q16 = (int32_t)next_x;
}

static void update_fighter(PotrebyMatch *match, uint32_t player_index)
{
    PotrebyFighterState *state = &match->fighters[player_index];
    const PotrebyFighterDef *definition = &match->definitions[player_index];

    if (state->action == (uint8_t)POTREBY_ACTION_HITSTUN) {
        if (state->action_frame > 0U) --state->action_frame;
        if (state->action_frame == 0U) {
            state->action = (uint8_t)POTREBY_ACTION_IDLE;
        }
        return;
    }

    if (state->action == (uint8_t)POTREBY_ACTION_ATTACK) {
        const PotrebyMoveDef *move = &definition->moves[state->current_move_index];
        const uint64_t total = (uint64_t)move->startup_frames
            + (uint64_t)move->active_frames
            + (uint64_t)move->recovery_frames;
        if (state->action_frame < UINT32_MAX) ++state->action_frame;
        if ((uint64_t)state->action_frame >= total) {
            state->action = (uint8_t)POTREBY_ACTION_IDLE;
            state->action_frame = 0U;
            state->hit_registered = 0U;
        }
        return;
    }

    if ((state->input_mask & POTREBY_BUTTON_BLOCK) != 0U) {
        state->action = (uint8_t)POTREBY_ACTION_BLOCK;
        state->action_frame = 0U;
        return;
    }
    if (state->action == (uint8_t)POTREBY_ACTION_BLOCK) {
        state->action = (uint8_t)POTREBY_ACTION_IDLE;
    }

    if ((state->input_mask & POTREBY_BUTTON_ATTACK) != 0U) {
        state->current_move_index = 0U;
        state->action = (uint8_t)POTREBY_ACTION_ATTACK;
        state->action_frame = 0U;
        state->hit_registered = 0U;
        return;
    }

    state->action = (uint8_t)POTREBY_ACTION_IDLE;
    move_fighter(match, player_index);
}

static int rectangles_overlap(
    int64_t a_left,
    int64_t a_top,
    int64_t a_width,
    int64_t a_height,
    int64_t b_left,
    int64_t b_top,
    int64_t b_width,
    int64_t b_height
)
{
    return a_left < b_left + b_width
        && a_left + a_width > b_left
        && a_top < b_top + b_height
        && a_top + a_height > b_top;
}

static int attack_hits(
    const PotrebyMatch *match,
    uint32_t attacker_index,
    uint32_t defender_index
)
{
    const PotrebyFighterState *attacker = &match->fighters[attacker_index];
    const PotrebyFighterState *defender = &match->fighters[defender_index];
    const PotrebyFighterDef *attacker_def = &match->definitions[attacker_index];
    const PotrebyFighterDef *defender_def = &match->definitions[defender_index];
    const PotrebyMoveDef *move = &attacker_def->moves[attacker->current_move_index];
    const int64_t hit_width = (int64_t)move->hitbox_width_q16;
    const int64_t hit_height = (int64_t)move->hitbox_height_q16;
    const int64_t hit_left = attacker->facing > 0
        ? (int64_t)attacker->x_q16 + (int64_t)move->hitbox_offset_x_q16
        : (int64_t)attacker->x_q16 - (int64_t)move->hitbox_offset_x_q16 - hit_width;
    const int64_t hit_top = (int64_t)attacker->y_q16 + (int64_t)move->hitbox_offset_y_q16;
    const int64_t hurt_left = (int64_t)defender->x_q16
        - (int64_t)defender_def->body_width_q16 / INT64_C(2);

    if (defender->action == (uint8_t)POTREBY_ACTION_BLOCK) return 0;
    return rectangles_overlap(
        hit_left,
        hit_top,
        hit_width,
        hit_height,
        hurt_left,
        (int64_t)defender->y_q16,
        (int64_t)defender_def->body_width_q16,
        (int64_t)defender_def->body_height_q16
    );
}

PotrebyStatus potreby_match_step(PotrebyMatch *match)
{
    uint32_t index;
    uint32_t pending_damage[POTREBY_PLAYER_COUNT] = {0U, 0U};
    uint32_t pending_stun[POTREBY_PLAYER_COUNT] = {0U, 0U};

    if (!match_valid(match)) return POTREBY_MATCH_NOT_INITIALIZED;
    if (match->winner >= 0) return POTREBY_MATCH_OVER;
    if (match->tick_index == UINT64_MAX) return POTREBY_NUMERIC_OVERFLOW;

    update_fighter(match, 0U);
    update_fighter(match, 1U);

    if (match->fighters[0].x_q16 < match->fighters[1].x_q16) {
        match->fighters[0].facing = 1;
        match->fighters[1].facing = -1;
    } else if (match->fighters[0].x_q16 > match->fighters[1].x_q16) {
        match->fighters[0].facing = -1;
        match->fighters[1].facing = 1;
    }

    for (index = 0U; index < POTREBY_PLAYER_COUNT; ++index) {
        const PotrebyFighterState *attacker = &match->fighters[index];
        const PotrebyFighterDef *definition = &match->definitions[index];
        const uint32_t defender_index = index == 0U ? 1U : 0U;
        const PotrebyMoveDef *move;
        uint64_t active_end;

        if (attacker->action != (uint8_t)POTREBY_ACTION_ATTACK
            || attacker->hit_registered != 0U) {
            continue;
        }

        move = &definition->moves[attacker->current_move_index];
        active_end = (uint64_t)move->startup_frames + (uint64_t)move->active_frames;
        if ((uint64_t)attacker->action_frame < (uint64_t)move->startup_frames
            || (uint64_t)attacker->action_frame >= active_end) {
            continue;
        }

        if (attack_hits(match, index, defender_index)) {
            PotrebyFighterState *mutable_attacker = &match->fighters[index];
            mutable_attacker->hit_registered = 1U;
            pending_damage[defender_index] = move->damage;
            pending_stun[defender_index] = match->definitions[defender_index].hitstun_frames;
        }
    }

    for (index = 0U; index < POTREBY_PLAYER_COUNT; ++index) {
        if (pending_damage[index] > 0U) {
            PotrebyFighterState *defender = &match->fighters[index];
            defender->health = pending_damage[index] >= defender->health
                ? 0U
                : defender->health - pending_damage[index];
            defender->action = (uint8_t)POTREBY_ACTION_HITSTUN;
            defender->action_frame = pending_stun[index];
            defender->hit_registered = 0U;
            if (defender->health == 0U) {
                match->winner = (int8_t)(index == 0U ? 1 : 0);
            }
        }
    }

    ++match->tick_index;
    return POTREBY_OK;
}

const PotrebyFighterState *potreby_match_fighter(
    const PotrebyMatch *match,
    uint32_t player_index
)
{
    if (!match_valid(match) || player_index >= POTREBY_PLAYER_COUNT) return NULL;
    return &match->fighters[player_index];
}

PotrebyStatus potreby_match_digest(const PotrebyMatch *match, uint64_t *digest_out)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    uint32_t index;

    if (!match_valid(match)) return POTREBY_MATCH_NOT_INITIALIZED;
    if (digest_out == NULL) return POTREBY_INVALID_ARGUMENT;

    hash = hash_u32(hash, match->abi_major);
    hash = hash_u32(hash, match->abi_minor);
    hash = hash_i32(hash, match->stage_width_q16);
    hash = hash_u64(hash, match->tick_index);
    hash = hash_byte(hash, (uint8_t)match->winner);

    for (index = 0U; index < POTREBY_PLAYER_COUNT; ++index) {
        const PotrebyFighterState *state = &match->fighters[index];
        hash = hash_definition(hash, &match->definitions[index]);
        hash = hash_i32(hash, state->x_q16);
        hash = hash_i32(hash, state->y_q16);
        hash = hash_u32(hash, state->health);
        hash = hash_byte(hash, (uint8_t)state->facing);
        hash = hash_byte(hash, state->action);
        hash = hash_u32(hash, state->action_frame);
        hash = hash_u32(hash, state->current_move_index);
        hash = hash_u32(hash, state->hit_registered);
        hash = hash_u32(hash, state->input_mask);
    }

    *digest_out = hash;
    return POTREBY_OK;
}

const char *potreby_status_name(PotrebyStatus status)
{
    switch (status) {
        case POTREBY_OK: return "ok";
        case POTREBY_INVALID_ARGUMENT: return "invalid argument";
        case POTREBY_ABI_MISMATCH: return "ABI mismatch";
        case POTREBY_ROSTER_MISMATCH: return "roster must be Ivan versus Mora";
        case POTREBY_MATCH_NOT_INITIALIZED: return "match not initialized";
        case POTREBY_MATCH_OVER: return "match is over";
        case POTREBY_NUMERIC_OVERFLOW: return "numeric overflow";
        default: return "unknown Potreby status";
    }
}
