#include "potreby/combat.h"

#include <limits.h>
#include <string.h>

#define POTREBY_KNOWN_BUTTONS ((uint16_t)(POTREBY_BUTTON_LEFT | POTREBY_BUTTON_RIGHT | \
    POTREBY_BUTTON_LIGHT | POTREBY_BUTTON_HEAVY | POTREBY_BUTTON_SPECIAL | POTREBY_BUTTON_GUARD | POTREBY_BUTTON_JUMP))
#define POTREBY_ATTACK_BUTTONS ((uint16_t)(POTREBY_BUTTON_LIGHT | POTREBY_BUTTON_HEAVY | POTREBY_BUTTON_SPECIAL))
#define POTREBY_COMBO_TIMEOUT_FRAMES 48U
#define POTREBY_MIN_COMBO_SCALE_PERCENT 50U
#define POTREBY_LAYER_BASE 100

static const PotrebyFighterDefinition fighter_ivan = {
    "ivan", "Ivan", 1000U, 4U, UINT32_C(0xFFFFE600),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {5U, 2U, 11U, 53U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 22U, 101U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {15U, 4U, 30U, 159U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_mora = {
    "mora", "Mora", 960U, 5U, UINT32_C(0xFFB191FF),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {4U, 2U, 10U, 48U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 21U, 92U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {14U, 4U, 29U, 170U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_kurt = {
    "kurt", "Kurt", 940U, 4U, UINT32_C(0xFF5EA5E6),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {5U, 2U, 11U, 58U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 22U, 110U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {15U, 4U, 30U, 153U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_vita = {
    "vita", "Vita", 980U, 4U, UINT32_C(0xFF50AAFF),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {4U, 2U, 10U, 51U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 21U, 98U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {14U, 4U, 29U, 158U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_r01 = {
    "r01", "R-01", 1080U, 2U, UINT32_C(0xFFFFE04A),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {6U, 2U, 14U, 61U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {10U, 3U, 25U, 115U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {16U, 4U, 32U, 176U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_blop = {
    "blop", "Blop", 1030U, 3U, UINT32_C(0xFFFFB540),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {5U, 2U, 13U, 59U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {10U, 3U, 24U, 111U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {16U, 4U, 32U, 165U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_shadow = {
    "shadow", "Shadow", 930U, 5U, UINT32_C(0xFFB191FF),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {4U, 2U, 10U, 55U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 21U, 104U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {14U, 4U, 29U, 156U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_skech = {
    "skech", "Skech", 1010U, 3U, UINT32_C(0xFFD2DCF8),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {5U, 2U, 13U, 62U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {10U, 3U, 24U, 118U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {16U, 4U, 32U, 154U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_vera = {
    "vera", "Vera", 970U, 4U, UINT32_C(0xFFFFD34B),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {5U, 2U, 11U, 57U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 22U, 108U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {15U, 4U, 30U, 163U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_leya = {
    "leya", "Leia", 945U, 5U, UINT32_C(0xFFDCC288),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {4U, 2U, 10U, 47U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {8U, 3U, 20U, 89U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {14U, 4U, 28U, 149U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_marta = {
    "marta", "Marta", 950U, 4U, UINT32_C(0xFFF5814F),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {5U, 2U, 11U, 61U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 22U, 115U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {15U, 4U, 30U, 161U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_nika = {
    "nika", "Nika", 980U, 5U, UINT32_C(0xFFBBB4CD),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {4U, 2U, 10U, 55U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 21U, 105U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {14U, 4U, 29U, 158U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_boris = {
    "boris", "Boris", 1080U, 3U, UINT32_C(0xFFFFE600),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {6U, 2U, 14U, 64U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {10U, 3U, 25U, 121U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {16U, 4U, 32U, 171U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_max = {
    "max", "Max", 930U, 5U, UINT32_C(0xFFF450BC),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {4U, 2U, 10U, 59U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {8U, 3U, 20U, 112U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {14U, 4U, 28U, 168U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition fighter_shcherbaty = {
    "shcherbaty", "Shcherbaty", 980U, 4U, UINT32_C(0xFFDA8E3D),
    {-18, -76, 36, 76}, {-16, -64, 32, 64},
    {
        {4U, 2U, 10U, 55U, 16U, 10U, 3U, 10U, 0U, 8, {12, -62, 32, 28}},
        {9U, 3U, 21U, 104U, 24U, 14U, 5U, 10U, 0U, 14, {14, -66, 48, 34}},
        {14U, 4U, 29U, 181U, 31U, 18U, 7U, 10U, 0U, 22, {18, -70, 62, 42}}
    }
};

static const PotrebyFighterDefinition *const fighter_roster[POTREBY_ROSTER_COUNT] = {
    &fighter_ivan,
    &fighter_mora,
    &fighter_kurt,
    &fighter_vita,
    &fighter_r01,
    &fighter_blop,
    &fighter_shadow,
    &fighter_skech,
    &fighter_vera,
    &fighter_leya,
    &fighter_marta,
    &fighter_nika,
    &fighter_boris,
    &fighter_max,
    &fighter_shcherbaty
};

typedef struct WorldRect {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} WorldRect;

static int string_equal(const char *left, const char *right) {
    if (left == NULL || right == NULL) return 0;
    return strcmp(left, right) == 0;
}

static int rect_valid(PotrebyRect rect) {
    return rect.width > 0 && rect.height > 0 &&
           rect.width <= 512 && rect.height <= 512 &&
           rect.x >= -256 && rect.x <= 256 &&
           rect.y >= -256 && rect.y <= 64;
}

size_t potreby_fighter_count(void) {
    return POTREBY_ROSTER_COUNT;
}

const PotrebyFighterDefinition *potreby_fighter_at(size_t index) {
    if (index >= POTREBY_ROSTER_COUNT) return NULL;
    return fighter_roster[index];
}

const PotrebyFighterDefinition *potreby_fighter_find(const char *fighter_id) {
    if (fighter_id == NULL) return NULL;
    for (size_t index = 0U; index < POTREBY_ROSTER_COUNT; ++index) {
        const PotrebyFighterDefinition *fighter = fighter_roster[index];
        if (string_equal(fighter_id, fighter->id)) return fighter;
    }
    return NULL;
}

PotrebyStatus potreby_fighter_definition_validate(const PotrebyFighterDefinition *definition) {
    if (definition == NULL || definition->id == NULL || definition->display_name == NULL ||
        definition->id[0] == '\0' || definition->display_name[0] == '\0') {
        return POTREBY_INVALID_DEFINITION;
    }
    if (definition->max_health == 0U || definition->max_health > POTREBY_MAX_HEALTH ||
        definition->walk_speed_px_per_frame == 0U ||
        definition->walk_speed_px_per_frame > 32U ||
        !rect_valid(definition->hurtbox) || !rect_valid(definition->pushbox)) {
        return POTREBY_INVALID_DEFINITION;
    }
    for (uint32_t index = 0U; index < POTREBY_MOVE_COUNT; ++index) {
        const PotrebyMoveDefinition *move = &definition->moves[index];
        if (move->startup_frames == 0U || move->startup_frames > POTREBY_MAX_STARTUP_FRAMES ||
            move->active_frames == 0U || move->active_frames > POTREBY_MAX_ACTIVE_FRAMES ||
            move->recovery_frames > POTREBY_MAX_RECOVERY_FRAMES || move->damage == 0U ||
            move->hitstun_frames == 0U || move->hitstun_frames > POTREBY_MAX_STUN_FRAMES ||
            move->blockstun_frames == 0U || move->blockstun_frames > POTREBY_MAX_STUN_FRAMES ||
            move->hitstop_frames > 30U || move->chip_percent > 100U ||
            move->pushback_px < 0 || move->pushback_px > 128 ||
            move->reserved != 0U || !rect_valid(move->hitbox)) {
            return POTREBY_INVALID_DEFINITION;
        }
    }
    return POTREBY_OK;
}

static void enter_state(PotrebyFighter *fighter, PotrebyFighterState state) {
    fighter->state = state;
    fighter->state_frames = 0U;
}

static void fighter_initialize(
    PotrebyFighter *fighter,
    const PotrebyFighterDefinition *definition,
    int32_t x_px,
    int16_t facing
) {
    memset(fighter, 0, sizeof(*fighter));
    fighter->definition = definition;
    fighter->x_px = x_px;
    fighter->previous_x_px = x_px;
    fighter->facing = facing;
    fighter->health = definition->max_health;
    fighter->state = POTREBY_STATE_IDLE;
    fighter->grounded = 1U;
}

PotrebyStatus potreby_match_init(
    PotrebyMatch *match,
    const char *player_one_fighter_id,
    const char *player_two_fighter_id,
    uint16_t arena_width_px,
    uint16_t round_seconds
) {
    return potreby_match_init_seeded(match, player_one_fighter_id, player_two_fighter_id,
        arena_width_px, round_seconds, POTREBY_DEFAULT_SEED);
}

PotrebyStatus potreby_match_init_seeded(
    PotrebyMatch *match,
    const char *player_one_fighter_id,
    const char *player_two_fighter_id,
    uint16_t arena_width_px,
    uint16_t round_seconds,
    uint64_t seed
) {
    const PotrebyFighterDefinition *player_one;
    const PotrebyFighterDefinition *player_two;
    if (match == NULL || player_one_fighter_id == NULL || player_two_fighter_id == NULL) {
        return POTREBY_INVALID_ARGUMENT;
    }
    if (arena_width_px < POTREBY_MIN_ARENA_WIDTH_PX ||
        arena_width_px > POTREBY_MAX_ARENA_WIDTH_PX ||
        round_seconds == 0U || round_seconds > POTREBY_MAX_ROUND_SECONDS) {
        return POTREBY_INVALID_ARGUMENT;
    }
    player_one = potreby_fighter_find(player_one_fighter_id);
    player_two = potreby_fighter_find(player_two_fighter_id);
    if (player_one == NULL || player_two == NULL) return POTREBY_INVALID_DEFINITION;
    if (player_one == player_two) return POTREBY_INVALID_ARGUMENT;
    if (potreby_fighter_definition_validate(player_one) != POTREBY_OK ||
        potreby_fighter_definition_validate(player_two) != POTREBY_OK) {
        return POTREBY_INVALID_DEFINITION;
    }

    memset(match, 0, sizeof(*match));
    match->magic = POTREBY_MATCH_MAGIC;
    match->seed = seed;
    match->rng_state = seed + UINT64_C(0x9E3779B97F4A7C15);
    match->arena_width_px = arena_width_px;
    match->round_index = 1U;
    match->rounds_to_win = 2U;
    match->round_duration_frames = (uint32_t)round_seconds * POTREBY_FRAME_RATE_HZ;
    match->timer_frames = match->round_duration_frames;
    match->state = POTREBY_ROUND_FIGHTING;
    fighter_initialize(&match->fighters[0], player_one, (int32_t)arena_width_px / 4, 1);
    fighter_initialize(&match->fighters[1], player_two, (int32_t)arena_width_px * 3 / 4, -1);
    return POTREBY_OK;
}

static int match_valid(const PotrebyMatch *match) {
    return match != NULL && match->magic == POTREBY_MATCH_MAGIC &&
           match->arena_width_px >= POTREBY_MIN_ARENA_WIDTH_PX &&
           match->fighters[0].definition != NULL && match->fighters[1].definition != NULL;
}

static uint32_t pcg32_next(uint64_t *state) {
    const uint64_t old_state = *state;
    const uint32_t value = (uint32_t)(((old_state >> 18U) ^ old_state) >> 27U);
    const uint32_t rotation = (uint32_t)(old_state >> 59U);
    *state = old_state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
    return (value >> rotation) | (value << ((0U - rotation) & 31U));
}

uint32_t potreby_match_random_u32(PotrebyMatch *match) {
    if (!match_valid(match)) return 0U;
    return pcg32_next(&match->rng_state);
}

static int attack_button_move(uint16_t pressed_buttons, PotrebyMoveKind *move_out) {
    if ((pressed_buttons & (uint16_t)POTREBY_BUTTON_SPECIAL) != 0U) {
        *move_out = POTREBY_MOVE_SPECIAL;
        return 1;
    }
    if ((pressed_buttons & (uint16_t)POTREBY_BUTTON_HEAVY) != 0U) {
        *move_out = POTREBY_MOVE_HEAVY;
        return 1;
    }
    if ((pressed_buttons & (uint16_t)POTREBY_BUTTON_LIGHT) != 0U) {
        *move_out = POTREBY_MOVE_LIGHT;
        return 1;
    }
    return 0;
}

PotrebyStatus potreby_match_submit_input(
    PotrebyMatch *match,
    uint8_t player_index,
    uint64_t sequence,
    uint16_t buttons
) {
    PotrebyFighter *fighter;
    PotrebyMoveKind requested_move;
    uint16_t pressed_buttons;
    uint8_t tail;
    if (!match_valid(match)) return POTREBY_INVALID_ARGUMENT;
    if (match->state != POTREBY_ROUND_FIGHTING) return POTREBY_MATCH_FINISHED;
    if (player_index >= POTREBY_FIGHTER_COUNT || sequence == 0U ||
        (buttons & (uint16_t)~POTREBY_KNOWN_BUTTONS) != 0U) {
        return POTREBY_INVALID_ARGUMENT;
    }
    fighter = &match->fighters[player_index];
    if (sequence <= fighter->last_input_sequence) return POTREBY_STALE_SEQUENCE;

    pressed_buttons = (uint16_t)(buttons & (uint16_t)~fighter->previous_buttons);
    if ((pressed_buttons & (uint16_t)POTREBY_BUTTON_JUMP) != 0U) {
        fighter->jump_requested = 1U;
    }
    if (attack_button_move(pressed_buttons, &requested_move) &&
        fighter->input_count >= POTREBY_INPUT_BUFFER_CAPACITY) {
        return POTREBY_INPUT_BUFFER_FULL;
    }

    fighter->held_buttons = buttons;
    fighter->previous_buttons = buttons;
    fighter->last_input_sequence = sequence;
    if (attack_button_move(pressed_buttons, &requested_move)) {
        tail = (uint8_t)((fighter->input_head + fighter->input_count) % POTREBY_INPUT_BUFFER_CAPACITY);
        memset(&fighter->input_buffer[tail], 0, sizeof(fighter->input_buffer[tail]));
        fighter->input_buffer[tail].frame_index = match->frame_index;
        fighter->input_buffer[tail].sequence = sequence;
        fighter->input_buffer[tail].move_kind = (uint8_t)requested_move;
        ++fighter->input_count;
    }
    return POTREBY_OK;
}

static void input_buffer_expire(PotrebyMatch *match, PotrebyFighter *fighter) {
    while (fighter->input_count > 0U) {
        const PotrebyBufferedMove *pending = &fighter->input_buffer[fighter->input_head];
        if (match->frame_index <= pending->frame_index ||
            match->frame_index - pending->frame_index <= POTREBY_INPUT_BUFFER_WINDOW_FRAMES) {
            break;
        }
        memset(&fighter->input_buffer[fighter->input_head], 0,
               sizeof(fighter->input_buffer[fighter->input_head]));
        fighter->input_head = (uint8_t)((fighter->input_head + 1U) % POTREBY_INPUT_BUFFER_CAPACITY);
        --fighter->input_count;
    }
}

static void process_fighter_input(PotrebyMatch *match, PotrebyFighter *fighter) {
    PotrebyBufferedMove pending;
    input_buffer_expire(match, fighter);
    if (fighter->jump_requested != 0U) {
        if (fighter->grounded != 0U && fighter->state == POTREBY_STATE_IDLE) {
            fighter->vertical_velocity_px_per_frame =
                (int16_t)POTREBY_JUMP_INITIAL_VELOCITY_PX_PER_FRAME;
            fighter->grounded = 0U;
        }
        fighter->jump_requested = 0U;
    }
    if (fighter->state != POTREBY_STATE_IDLE) return;
    if ((fighter->held_buttons & (uint16_t)POTREBY_BUTTON_GUARD) == 0U) {
        const int move_left = (fighter->held_buttons & (uint16_t)POTREBY_BUTTON_LEFT) != 0U;
        const int move_right = (fighter->held_buttons & (uint16_t)POTREBY_BUTTON_RIGHT) != 0U;
        if (move_left != move_right) {
            fighter->x_px += move_left
                ? -(int32_t)fighter->definition->walk_speed_px_per_frame
                : (int32_t)fighter->definition->walk_speed_px_per_frame;
        }
    }
    if ((fighter->held_buttons & (uint16_t)POTREBY_BUTTON_GUARD) != 0U ||
        fighter->input_count == 0U) {
        return;
    }

    pending = fighter->input_buffer[fighter->input_head];
    memset(&fighter->input_buffer[fighter->input_head], 0,
           sizeof(fighter->input_buffer[fighter->input_head]));
    fighter->input_head = (uint8_t)((fighter->input_head + 1U) % POTREBY_INPUT_BUFFER_CAPACITY);
    --fighter->input_count;
    if (pending.move_kind < POTREBY_MOVE_COUNT) {
        fighter->current_move = pending.move_kind;
        fighter->has_hit = 0U;
        enter_state(fighter, POTREBY_STATE_STARTUP);
    }
}

static void advance_fighter_vertical(PotrebyFighter *fighter) {
    if (fighter == NULL || fighter->grounded != 0U) return;
    fighter->y_px += (int32_t)fighter->vertical_velocity_px_per_frame;
    fighter->vertical_velocity_px_per_frame = (int16_t)(
        fighter->vertical_velocity_px_per_frame - (int16_t)POTREBY_JUMP_GRAVITY_PX_PER_FRAME);
    if (fighter->y_px <= 0) {
        fighter->y_px = 0;
        fighter->vertical_velocity_px_per_frame = 0;
        fighter->grounded = 1U;
    }
}

static WorldRect world_rect(const PotrebyFighter *fighter, PotrebyRect local_rect) {
    int32_t local_x = local_rect.x;
    if (fighter->facing < 0) {
        local_x = -(local_x + (int32_t)local_rect.width);
    }
    {
        const int32_t left = fighter->x_px + local_x;
        const int32_t top = (int32_t)local_rect.y - fighter->y_px;
        return (WorldRect){left, top, left + local_rect.width, top + local_rect.height};
    }
}

static int rectangles_overlap(WorldRect left, WorldRect right) {
    return left.left < right.right && left.right > right.left &&
           left.top < right.bottom && left.bottom > right.top;
}

static void update_facing(PotrebyMatch *match) {
    if (match->fighters[0].x_px < match->fighters[1].x_px) {
        match->fighters[0].facing = 1;
        match->fighters[1].facing = -1;
    } else if (match->fighters[0].x_px > match->fighters[1].x_px) {
        match->fighters[0].facing = -1;
        match->fighters[1].facing = 1;
    }
}

static void fighter_clamp_to_arena(const PotrebyMatch *match, PotrebyFighter *fighter) {
    const int32_t half_width = fighter->definition->pushbox.width / 2;
    const int32_t minimum = half_width;
    const int32_t maximum = (int32_t)match->arena_width_px - half_width;
    if (fighter->x_px < minimum) fighter->x_px = minimum;
    if (fighter->x_px > maximum) fighter->x_px = maximum;
}

static void separate_pushboxes(PotrebyMatch *match) {
    PotrebyFighter *left_fighter = &match->fighters[0];
    PotrebyFighter *right_fighter = &match->fighters[1];
    WorldRect left_box = world_rect(left_fighter, left_fighter->definition->pushbox);
    WorldRect right_box = world_rect(right_fighter, right_fighter->definition->pushbox);
    int32_t overlap;
    if (!rectangles_overlap(left_box, right_box)) return;
    overlap = (left_box.right < right_box.right ? left_box.right : right_box.right) -
              (left_box.left > right_box.left ? left_box.left : right_box.left);
    if (overlap <= 0) return;
    if (left_fighter->x_px <= right_fighter->x_px) {
        const int32_t left_shift = (overlap + 1) / 2;
        left_fighter->x_px -= left_shift;
        right_fighter->x_px += overlap - left_shift;
    } else {
        const int32_t right_shift = (overlap + 1) / 2;
        right_fighter->x_px -= overlap - right_shift;
        left_fighter->x_px += right_shift;
    }
    fighter_clamp_to_arena(match, left_fighter);
    fighter_clamp_to_arena(match, right_fighter);
}

static uint16_t scaled_damage(const PotrebyFighter *attacker, const PotrebyMoveDefinition *move) {
    uint16_t scale = 100U;
    if (attacker->combo_hits > 0U) {
        const uint32_t reduction = (uint32_t)attacker->combo_hits * 10U;
        scale = reduction >= 50U ? POTREBY_MIN_COMBO_SCALE_PERCENT : (uint16_t)(100U - reduction);
    }
    {
        const uint32_t damage = ((uint32_t)move->damage * scale) / 100U;
        return damage == 0U ? 1U : (uint16_t)damage;
    }
}

static void apply_pushback(const PotrebyMatch *match, PotrebyFighter *defender, int16_t pushback_px) {
    defender->x_px -= (int32_t)defender->facing * (int32_t)pushback_px;
    fighter_clamp_to_arena(match, defender);
}

static void apply_hit(
    PotrebyMatch *match,
    uint8_t attacker_index,
    uint8_t defender_index,
    const PotrebyMoveDefinition *move
) {
    PotrebyFighter *attacker = &match->fighters[attacker_index];
    PotrebyFighter *defender = &match->fighters[defender_index];
    uint16_t damage = scaled_damage(attacker, move);
    attacker->has_hit = 1U;

    if ((defender->held_buttons & (uint16_t)POTREBY_BUTTON_GUARD) != 0U &&
        defender->state == POTREBY_STATE_IDLE) {
        uint16_t chip = (uint16_t)(((uint32_t)damage * move->chip_percent) / 100U);
        if (chip == 0U && move->chip_percent > 0U) chip = 1U;
        defender->health = defender->health > chip ? (uint16_t)(defender->health - chip) : 1U;
        defender->stun_frames = move->blockstun_frames;
        enter_state(defender, POTREBY_STATE_BLOCKSTUN);
    } else {
        attacker->combo_timer_frames = POTREBY_COMBO_TIMEOUT_FRAMES;
        if (attacker->combo_hits < UINT16_MAX) ++attacker->combo_hits;
        defender->health = defender->health > damage ? (uint16_t)(defender->health - damage) : 0U;
        defender->stun_frames = move->hitstun_frames;
        if (defender->health == 0U) {
            enter_state(defender, POTREBY_STATE_KO);
        } else {
            enter_state(defender, POTREBY_STATE_HITSTUN);
        }
        defender->combo_hits = 0U;
        defender->combo_timer_frames = 0U;
    }
    apply_pushback(match, defender, move->pushback_px);
    if (move->hitstop_frames > match->hitstop_remaining) {
        match->hitstop_remaining = (uint8_t)move->hitstop_frames;
    }
}

static void resolve_attacks(PotrebyMatch *match, int state_changed[POTREBY_FIGHTER_COUNT]) {
    int active[POTREBY_FIGHTER_COUNT] = {0, 0};
    int connects[POTREBY_FIGHTER_COUNT] = {0, 0};
    WorldRect hitboxes[POTREBY_FIGHTER_COUNT];
    const uint8_t defender_for[POTREBY_FIGHTER_COUNT] = {1U, 0U};

    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyFighter *fighter = &match->fighters[index];
        if (fighter->state == POTREBY_STATE_ACTIVE && fighter->has_hit == 0U) {
            active[index] = 1;
            hitboxes[index] = world_rect(fighter,
                fighter->definition->moves[fighter->current_move].hitbox);
        }
    }
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        if (active[index] != 0) {
            const PotrebyFighter *defender = &match->fighters[defender_for[index]];
            const WorldRect hurtbox = world_rect(defender, defender->definition->hurtbox);
            connects[index] = rectangles_overlap(hitboxes[index], hurtbox);
        }
    }
    /* Resolve from the pre-hit snapshot: simultaneous active attacks can trade. */
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        if (connects[index] != 0) {
            PotrebyFighter *attacker = &match->fighters[index];
            const PotrebyMoveDefinition *move =
                &attacker->definition->moves[attacker->current_move];
            apply_hit(match, index, defender_for[index], move);
            state_changed[index] = 1;
            state_changed[defender_for[index]] = 1;
        }
    }
}

static void advance_fighter_state(PotrebyFighter *fighter) {
    if (fighter->combo_timer_frames > 0U) {
        --fighter->combo_timer_frames;
        if (fighter->combo_timer_frames == 0U) fighter->combo_hits = 0U;
    }
    switch (fighter->state) {
        case POTREBY_STATE_STARTUP: {
            const PotrebyMoveDefinition *move = &fighter->definition->moves[fighter->current_move];
            if (fighter->state_frames < UINT16_MAX) ++fighter->state_frames;
            if (fighter->state_frames >= move->startup_frames) enter_state(fighter, POTREBY_STATE_ACTIVE);
            break;
        }
        case POTREBY_STATE_ACTIVE: {
            const PotrebyMoveDefinition *move = &fighter->definition->moves[fighter->current_move];
            if (fighter->state_frames < UINT16_MAX) ++fighter->state_frames;
            if (fighter->state_frames >= move->active_frames) {
                enter_state(fighter, move->recovery_frames == 0U
                    ? POTREBY_STATE_IDLE : POTREBY_STATE_RECOVERY);
            }
            break;
        }
        case POTREBY_STATE_RECOVERY: {
            const PotrebyMoveDefinition *move = &fighter->definition->moves[fighter->current_move];
            if (fighter->state_frames < UINT16_MAX) ++fighter->state_frames;
            if (fighter->state_frames >= move->recovery_frames) enter_state(fighter, POTREBY_STATE_IDLE);
            break;
        }
        case POTREBY_STATE_HITSTUN:
        case POTREBY_STATE_BLOCKSTUN:
            if (fighter->state_frames < UINT16_MAX) ++fighter->state_frames;
            if (fighter->state_frames >= fighter->stun_frames) enter_state(fighter, POTREBY_STATE_IDLE);
            break;
        case POTREBY_STATE_IDLE:
        case POTREBY_STATE_KO:
        default:
            break;
    }
}

static void finish_round(PotrebyMatch *match, PotrebyRoundResult result) {
    match->state = POTREBY_ROUND_OVER;
    match->result = result;
    if (result == POTREBY_RESULT_PLAYER_ONE && match->round_wins[0] < UINT8_MAX) {
        ++match->round_wins[0];
    } else if (result == POTREBY_RESULT_PLAYER_TWO && match->round_wins[1] < UINT8_MAX) {
        ++match->round_wins[1];
    }
    if (match->round_wins[0] >= match->rounds_to_win ||
        match->round_wins[1] >= match->rounds_to_win) {
        match->state = POTREBY_MATCH_OVER;
    }
}

static void adjudicate_round(PotrebyMatch *match) {
    const int player_one_ko = match->fighters[0].health == 0U;
    const int player_two_ko = match->fighters[1].health == 0U;
    if (player_one_ko && player_two_ko) {
        match->fighters[0].state = POTREBY_STATE_KO;
        match->fighters[1].state = POTREBY_STATE_KO;
        finish_round(match, POTREBY_RESULT_DRAW);
    } else if (player_two_ko) {
        match->fighters[1].state = POTREBY_STATE_KO;
        finish_round(match, POTREBY_RESULT_PLAYER_ONE);
    } else if (player_one_ko) {
        match->fighters[0].state = POTREBY_STATE_KO;
        finish_round(match, POTREBY_RESULT_PLAYER_TWO);
    } else if (match->timer_frames == 0U) {
        if (match->fighters[0].health > match->fighters[1].health) {
            finish_round(match, POTREBY_RESULT_PLAYER_ONE);
        } else if (match->fighters[1].health > match->fighters[0].health) {
            finish_round(match, POTREBY_RESULT_PLAYER_TWO);
        } else {
            finish_round(match, POTREBY_RESULT_DRAW);
        }
    }
}

PotrebyStatus potreby_match_step(PotrebyMatch *match) {
    if (!match_valid(match)) return POTREBY_INVALID_ARGUMENT;
    if (match->state != POTREBY_ROUND_FIGHTING) return POTREBY_MATCH_FINISHED;
    if (match->step_index == UINT64_MAX) return POTREBY_INVALID_ARGUMENT;
    if (match->hitstop_remaining > 0U) {
        ++match->step_index;
        for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
            match->fighters[index].previous_x_px = match->fighters[index].x_px;
            match->fighters[index].previous_y_px = match->fighters[index].y_px;
        }
        --match->hitstop_remaining;
        return POTREBY_OK;
    }
    if (match->frame_index == UINT64_MAX || match->round_frame == UINT32_MAX) {
        return POTREBY_INVALID_ARGUMENT;
    }

    ++match->step_index;
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        match->fighters[index].previous_x_px = match->fighters[index].x_px;
        match->fighters[index].previous_y_px = match->fighters[index].y_px;
    }
    ++match->frame_index;
    ++match->round_frame;
    if (match->timer_frames > 0U) --match->timer_frames;
    update_facing(match);
    process_fighter_input(match, &match->fighters[0]);
    process_fighter_input(match, &match->fighters[1]);
    advance_fighter_vertical(&match->fighters[0]);
    advance_fighter_vertical(&match->fighters[1]);
    fighter_clamp_to_arena(match, &match->fighters[0]);
    fighter_clamp_to_arena(match, &match->fighters[1]);
    separate_pushboxes(match);
    update_facing(match);
    {
        int state_changed[POTREBY_FIGHTER_COUNT] = {0, 0};
        resolve_attacks(match, state_changed);
        for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
            if (state_changed[index] == 0) advance_fighter_state(&match->fighters[index]);
        }
    }
    adjudicate_round(match);
    return POTREBY_OK;
}

PotrebyStatus potreby_match_next_round(PotrebyMatch *match) {
    const PotrebyFighterDefinition *player_one;
    const PotrebyFighterDefinition *player_two;
    const uint8_t player_one_wins = match != NULL ? match->round_wins[0] : 0U;
    const uint8_t player_two_wins = match != NULL ? match->round_wins[1] : 0U;
    if (!match_valid(match)) return POTREBY_INVALID_ARGUMENT;
    if (match->state == POTREBY_MATCH_OVER) return POTREBY_MATCH_FINISHED;
    if (match->state != POTREBY_ROUND_OVER) return POTREBY_ROUND_NOT_FINISHED;
    player_one = match->fighters[0].definition;
    player_two = match->fighters[1].definition;
    if (match->round_index == UINT16_MAX) return POTREBY_INVALID_ARGUMENT;

    ++match->round_index;
    match->round_frame = 0U;
    match->timer_frames = match->round_duration_frames;
    match->hitstop_remaining = 0U;
    match->state = POTREBY_ROUND_FIGHTING;
    match->result = POTREBY_RESULT_NONE;
    fighter_initialize(&match->fighters[0], player_one, (int32_t)match->arena_width_px / 4, 1);
    fighter_initialize(&match->fighters[1], player_two, (int32_t)match->arena_width_px * 3 / 4, -1);
    match->round_wins[0] = player_one_wins;
    match->round_wins[1] = player_two_wins;
    return POTREBY_OK;
}

static PotrebyRect active_hitbox(const PotrebyFighter *fighter) {
    if (fighter->state == POTREBY_STATE_ACTIVE && fighter->has_hit == 0U &&
        fighter->current_move < POTREBY_MOVE_COUNT) {
        return fighter->definition->moves[fighter->current_move].hitbox;
    }
    return (PotrebyRect){0, 0, 0, 0};
}

PotrebyStatus potreby_match_snapshot(const PotrebyMatch *match, PotrebyMatchSnapshot *snapshot_out) {
    if (!match_valid(match) || snapshot_out == NULL) return POTREBY_INVALID_ARGUMENT;
    memset(snapshot_out, 0, sizeof(*snapshot_out));
    snapshot_out->frame_index = match->frame_index;
    snapshot_out->round_frame = match->round_frame;
    snapshot_out->round_duration_frames = match->round_duration_frames;
    snapshot_out->timer_frames = match->timer_frames;
    snapshot_out->round_index = match->round_index;
    snapshot_out->round_wins[0] = match->round_wins[0];
    snapshot_out->round_wins[1] = match->round_wins[1];
    snapshot_out->state = match->state;
    snapshot_out->result = match->result;
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyFighter *fighter = &match->fighters[index];
        PotrebyFighterSnapshot *snapshot = &snapshot_out->fighters[index];
        snapshot->fighter_id = fighter->definition->id;
        snapshot->display_name = fighter->definition->display_name;
        snapshot->x_px = fighter->x_px;
        snapshot->previous_x_px = fighter->previous_x_px;
        snapshot->y_px = fighter->y_px;
        snapshot->previous_y_px = fighter->previous_y_px;
        snapshot->facing = fighter->facing;
        snapshot->health = fighter->health;
        snapshot->max_health = fighter->definition->max_health;
        snapshot->state = fighter->state;
        snapshot->state_frames = fighter->state_frames;
        snapshot->current_move = fighter->current_move;
        snapshot->is_guarding =
            (fighter->held_buttons & (uint16_t)POTREBY_BUTTON_GUARD) != 0U ? 1U : 0U;
        snapshot->is_moving = fighter->x_px != fighter->previous_x_px ? 1U : 0U;
        snapshot->combo_hits = fighter->combo_hits;
        snapshot->hurtbox = fighter->definition->hurtbox;
        snapshot->pushbox = fighter->definition->pushbox;
        snapshot->hitbox = active_hitbox(fighter);
        snapshot->has_active_hitbox = snapshot->hitbox.width > 0 ? 1U : 0U;
    }
    return POTREBY_OK;
}

PotrebyStatus potreby_match_publish_render_snapshot(
    const PotrebyMatch *match,
    DakGameWorld *render_world,
    const DakGameEntity render_entities[POTREBY_FIGHTER_COUNT],
    const uint64_t sprite_asset_ids[POTREBY_FIGHTER_COUNT]
) {
    DakGameTransform previous_transforms[POTREBY_FIGHTER_COUNT];
    if (!match_valid(match) || render_world == NULL || render_entities == NULL || sprite_asset_ids == NULL) {
        return POTREBY_INVALID_ARGUMENT;
    }
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const DakGameStatus status = dak_game_entity_get_transform(
            render_world, render_entities[index], &previous_transforms[index]);
        if (sprite_asset_ids[index] == 0U ||
            (status != DAK_GAME_OK && status != DAK_GAME_NOT_FOUND)) {
            return POTREBY_RENDER_SYNC_FAILED;
        }
    }
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyFighter *fighter = &match->fighters[index];
        const DakGameTransform transform = {
            fighter->x_px * DAK_GAME_ENGINE_Q16_ONE,
            -fighter->y_px * DAK_GAME_ENGINE_Q16_ONE,
            fighter->facing < 0 ? INT32_C(32768) : 0,
            DAK_GAME_ENGINE_Q16_ONE,
            DAK_GAME_ENGINE_Q16_ONE
        };
        const DakGameSprite sprite = {
            sprite_asset_ids[index],
            fighter->definition->accent_argb,
            POTREBY_LAYER_BASE + (int32_t)index
        };
        if (dak_game_entity_set_transform(render_world, render_entities[index], &transform) != DAK_GAME_OK ||
            dak_game_entity_set_sprite(render_world, render_entities[index], &sprite) != DAK_GAME_OK) {
            return POTREBY_RENDER_SYNC_FAILED;
        }
    }
    return POTREBY_OK;
}

static uint64_t hash_byte(uint64_t hash, uint8_t value) {
    return (hash ^ value) * UINT64_C(1099511628211);
}

static uint64_t hash_u64(uint64_t hash, uint64_t value) {
    for (uint32_t shift = 0U; shift < 64U; shift += 8U) {
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    }
    return hash;
}

static uint64_t hash_text(uint64_t hash, const char *value) {
    if (value == NULL) return hash_byte(hash, 0U);
    while (*value != '\0') {
        hash = hash_byte(hash, (uint8_t)*value);
        ++value;
    }
    return hash_byte(hash, 0U);
}

PotrebyStatus potreby_match_interpolated_x_q16(
    const PotrebyMatchSnapshot *snapshot,
    uint8_t fighter_index,
    uint32_t alpha_q16,
    int32_t *x_q16_out
) {
    int64_t previous_q16;
    int64_t delta_q16;
    int64_t result_q16;
    if (snapshot == NULL || x_q16_out == NULL || fighter_index >= POTREBY_FIGHTER_COUNT ||
        alpha_q16 > POTREBY_INTERPOLATION_ONE) {
        return POTREBY_INVALID_ARGUMENT;
    }
    previous_q16 = (int64_t)snapshot->fighters[fighter_index].previous_x_px *
        DAK_GAME_ENGINE_Q16_ONE;
    delta_q16 = ((int64_t)snapshot->fighters[fighter_index].x_px -
        snapshot->fighters[fighter_index].previous_x_px) * DAK_GAME_ENGINE_Q16_ONE;
    result_q16 = previous_q16 +
        (delta_q16 * (int64_t)alpha_q16) / POTREBY_INTERPOLATION_ONE;
    if (result_q16 < INT32_MIN || result_q16 > INT32_MAX) return POTREBY_INVALID_ARGUMENT;
    *x_q16_out = (int32_t)result_q16;
    return POTREBY_OK;
}

PotrebyStatus potreby_match_interpolated_y_q16(
    const PotrebyMatchSnapshot *snapshot,
    uint8_t fighter_index,
    uint32_t alpha_q16,
    int32_t *y_q16_out
) {
    int64_t previous_q16;
    int64_t delta_q16;
    int64_t result_q16;
    if (snapshot == NULL || y_q16_out == NULL || fighter_index >= POTREBY_FIGHTER_COUNT ||
        alpha_q16 > POTREBY_INTERPOLATION_ONE) {
        return POTREBY_INVALID_ARGUMENT;
    }
    previous_q16 = (int64_t)snapshot->fighters[fighter_index].previous_y_px *
        DAK_GAME_ENGINE_Q16_ONE;
    delta_q16 = ((int64_t)snapshot->fighters[fighter_index].y_px -
        snapshot->fighters[fighter_index].previous_y_px) * DAK_GAME_ENGINE_Q16_ONE;
    result_q16 = previous_q16 +
        (delta_q16 * (int64_t)alpha_q16) / POTREBY_INTERPOLATION_ONE;
    if (result_q16 < INT32_MIN || result_q16 > INT32_MAX) return POTREBY_INVALID_ARGUMENT;
    *y_q16_out = (int32_t)result_q16;
    return POTREBY_OK;
}

uint64_t potreby_match_state_digest(const PotrebyMatch *match) {
    uint64_t hash = UINT64_C(14695981039346656037);
    if (!match_valid(match)) return 0U;
    hash = hash_u64(hash, match->seed);
    hash = hash_u64(hash, match->rng_state);
    hash = hash_u64(hash, match->step_index);
    hash = hash_u64(hash, match->frame_index);
    hash = hash_u64(hash, match->round_frame);
    hash = hash_u64(hash, match->round_duration_frames);
    hash = hash_u64(hash, match->timer_frames);
    hash = hash_u64(hash, match->round_index);
    hash = hash_u64(hash, match->round_wins[0]);
    hash = hash_u64(hash, match->round_wins[1]);
    hash = hash_u64(hash, match->hitstop_remaining);
    hash = hash_u64(hash, match->state);
    hash = hash_u64(hash, match->result);
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyFighter *fighter = &match->fighters[index];
        hash = hash_text(hash, fighter->definition->id);
        hash = hash_u64(hash, (uint32_t)fighter->x_px);
        hash = hash_u64(hash, (uint32_t)fighter->previous_x_px);
        hash = hash_u64(hash, (uint32_t)fighter->y_px);
        hash = hash_u64(hash, (uint32_t)fighter->previous_y_px);
        hash = hash_u64(hash, (uint16_t)fighter->vertical_velocity_px_per_frame);
        hash = hash_u64(hash, fighter->grounded);
        hash = hash_u64(hash, fighter->jump_requested);
        hash = hash_u64(hash, (uint16_t)fighter->facing);
        hash = hash_u64(hash, fighter->health);
        hash = hash_u64(hash, fighter->state);
        hash = hash_u64(hash, fighter->state_frames);
        hash = hash_u64(hash, fighter->stun_frames);
        hash = hash_u64(hash, fighter->current_move);
        hash = hash_u64(hash, fighter->has_hit);
        hash = hash_u64(hash, fighter->held_buttons);
        hash = hash_u64(hash, fighter->previous_buttons);
        hash = hash_u64(hash, fighter->last_input_sequence);
        hash = hash_u64(hash, fighter->combo_hits);
        hash = hash_u64(hash, fighter->combo_timer_frames);
        hash = hash_u64(hash, fighter->input_head);
        hash = hash_u64(hash, fighter->input_count);
        for (uint8_t pending = 0U; pending < fighter->input_count; ++pending) {
            const uint8_t position = (uint8_t)((fighter->input_head + pending) % POTREBY_INPUT_BUFFER_CAPACITY);
            hash = hash_u64(hash, fighter->input_buffer[position].frame_index);
            hash = hash_u64(hash, fighter->input_buffer[position].sequence);
            hash = hash_u64(hash, fighter->input_buffer[position].move_kind);
        }
    }
    return hash;
}

const char *potreby_status_name(PotrebyStatus status) {
    switch (status) {
        case POTREBY_OK: return "ok";
        case POTREBY_INVALID_ARGUMENT: return "invalid argument";
        case POTREBY_INVALID_DEFINITION: return "invalid fighter definition";
        case POTREBY_STALE_SEQUENCE: return "stale input sequence";
        case POTREBY_INPUT_BUFFER_FULL: return "input buffer full";
        case POTREBY_MATCH_FINISHED: return "match finished";
        case POTREBY_ROUND_NOT_FINISHED: return "round is still active";
        case POTREBY_RENDER_SYNC_FAILED: return "render snapshot synchronization failed";
        default: return "unknown Potreby status";
    }
}

const char *potreby_fighter_state_name(PotrebyFighterState state) {
    switch (state) {
        case POTREBY_STATE_IDLE: return "Idle";
        case POTREBY_STATE_STARTUP: return "Startup";
        case POTREBY_STATE_ACTIVE: return "Active";
        case POTREBY_STATE_RECOVERY: return "Recovery";
        case POTREBY_STATE_HITSTUN: return "Hitstun";
        case POTREBY_STATE_BLOCKSTUN: return "Blockstun";
        case POTREBY_STATE_KO: return "KO";
        default: return "Unknown";
    }
}
