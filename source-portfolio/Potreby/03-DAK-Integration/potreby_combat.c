#include "dak/game/potreby_combat.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static const PotrebyFighterDefinition FIGHTERS[POTREBY_ARCHETYPE_COUNT] = {
    {
        1001U, POTREBY_ARCHETYPE_ACCELERATOR, "Arven", "Accelerator",
        930U, 100U,
        {3U, 2U, 7U, 7U, 52U, 0U, 81920},
        {7U, 2U, 11U, 15U, 86U, 0U, 95027},
        {4U, 3U, 17U, 28U, 124U, 0U, 114688}
    },
    {
        1002U, POTREBY_ARCHETYPE_ZONER, "Neris", "Zoner",
        960U, 100U,
        {5U, 2U, 8U, 7U, 46U, 0U, 127795},
        {8U, 3U, 13U, 15U, 78U, 0U, 167117},
        {10U, 3U, 20U, 28U, 118U, 0U, 206438}
    },
    {
        1003U, POTREBY_ARCHETYPE_COUNTER, "Mael", "Counter",
        990U, 110U,
        {4U, 2U, 7U, 7U, 51U, 0U, 85197},
        {7U, 2U, 10U, 14U, 84U, 0U, 101581},
        {3U, 3U, 18U, 25U, 112U, 0U, 111411}
    },
    {
        1004U, POTREBY_ARCHETYPE_BERSERK, "Droma", "Berserk",
        1010U, 105U,
        {5U, 2U, 9U, 8U, 60U, 0U, 85197},
        {8U, 2U, 14U, 15U, 108U, 0U, 101581},
        {7U, 3U, 20U, 30U, 146U, 0U, 121242}
    },
    {
        1005U, POTREBY_ARCHETYPE_TRICKSTER, "Siven", "Trickster",
        940U, 110U,
        {4U, 2U, 7U, 7U, 48U, 0U, 88474},
        {6U, 2U, 10U, 13U, 75U, 0U, 108134},
        {4U, 3U, 18U, 25U, 116U, 0U, 127795}
    },
    {
        1006U, POTREBY_ARCHETYPE_TANK, "Orna", "Tank",
        1120U, 120U,
        {6U, 2U, 10U, 8U, 58U, 0U, 81920},
        {9U, 3U, 15U, 16U, 116U, 0U, 104858},
        {8U, 3U, 22U, 32U, 152U, 0U, 124518}
    },
    {
        1007U, POTREBY_ARCHETYPE_STREET_BOXER, "Rauk", "Street Boxer",
        1000U, 105U,
        {4U, 2U, 7U, 7U, 55U, 0U, 85197},
        {7U, 2U, 11U, 14U, 91U, 0U, 101581},
        {5U, 3U, 18U, 28U, 132U, 0U, 117965}
    },
    {
        1008U, POTREBY_ARCHETYPE_GRAPPLER, "Tessa", "Grappler",
        1080U, 115U,
        {5U, 2U, 8U, 8U, 56U, 0U, 78643},
        {8U, 2U, 13U, 15U, 103U, 0U, 95027},
        {6U, 3U, 20U, 30U, 154U, 0U, 91750}
    }
};

typedef struct AttackIntent {
    uint32_t present;
    uint32_t action;
    uint32_t damage;
    int32_t range_q16;
    uint32_t repeat_count;
} AttackIntent;

static int32_t abs_diff_i32(int32_t left, int32_t right) {
    const int64_t diff = (int64_t)left - (int64_t)right;
    const int64_t magnitude = diff < 0 ? -diff : diff;
    return magnitude > INT32_MAX ? INT32_MAX : (int32_t)magnitude;
}

static const PotrebyMoveDefinition *move_definition(
    uint32_t archetype, uint32_t action
) {
    const PotrebyFighterDefinition *fighter;
    if (archetype >= POTREBY_ARCHETYPE_COUNT) return NULL;
    fighter = &FIGHTERS[archetype];
    switch (action) {
        case POTREBY_ACTION_LIGHT: return &fighter->light;
        case POTREBY_ACTION_HEAVY: return &fighter->heavy;
        case POTREBY_ACTION_SPECIAL: return &fighter->special;
        default: return NULL;
    }
}

static uint32_t move_total_ticks(const PotrebyMoveDefinition *move) {
    return (uint32_t)move->startup_ticks +
           (uint32_t)move->active_ticks +
           (uint32_t)move->recovery_ticks;
}

static int match_valid(const PotrebyMatch *match) {
    return match != NULL &&
           match->struct_size == (uint32_t)sizeof(*match) &&
           match->abi_major == POTREBY_COMBAT_ABI_MAJOR &&
           match->abi_minor <= POTREBY_COMBAT_ABI_MINOR &&
           match->initialized == 1U &&
           match->world_generation != 0U &&
           match->player1.archetype < POTREBY_ARCHETYPE_COUNT &&
           match->player2.archetype < POTREBY_ARCHETYPE_COUNT;
}

static void fighter_state_init(
    PotrebyFighterState *state,
    DakGameEntity entity,
    const PotrebyFighterDefinition *definition
) {
    memset(state, 0, sizeof(*state));
    state->entity = entity;
    state->archetype = definition->archetype;
    state->health = (int32_t)definition->max_health;
    state->stamina = (int32_t)definition->max_stamina;
    state->last_action = POTREBY_ACTION_NEUTRAL;
}

const char *potreby_status_name(PotrebyStatus status) {
    switch (status) {
        case POTREBY_OK: return "ok";
        case POTREBY_INVALID_ARGUMENT: return "invalid argument";
        case POTREBY_ABI_MISMATCH: return "Potreby combat ABI mismatch";
        case POTREBY_WORLD_MISMATCH: return "game world generation mismatch";
        case POTREBY_STALE_ENTITY: return "fighter entity handle is stale";
        case POTREBY_TICK_ORDER: return "combat tick must advance exactly once";
        case POTREBY_ROUND_OVER: return "round has ended";
        case POTREBY_MATCH_OVER: return "match has ended";
        default: return "unknown Potreby status";
    }
}

uint32_t potreby_fighter_count(void) {
    return (uint32_t)POTREBY_ARCHETYPE_COUNT;
}

const PotrebyFighterDefinition *potreby_fighter_at(uint32_t index) {
    return index < POTREBY_ARCHETYPE_COUNT ? &FIGHTERS[index] : NULL;
}

const PotrebyFighterDefinition *potreby_fighter_by_id(uint32_t id) {
    uint32_t index;
    for (index = 0U; index < POTREBY_ARCHETYPE_COUNT; ++index) {
        if (FIGHTERS[index].id == id) return &FIGHTERS[index];
    }
    return NULL;
}

PotrebyStatus potreby_match_init(
    PotrebyMatch *match,
    const DakGameWorld *world,
    DakGameEntity player1_entity,
    uint32_t player1_fighter_id,
    DakGameEntity player2_entity,
    uint32_t player2_fighter_id
) {
    const PotrebyFighterDefinition *fighter1 = potreby_fighter_by_id(player1_fighter_id);
    const PotrebyFighterDefinition *fighter2 = potreby_fighter_by_id(player2_fighter_id);
    DakGameTransform transform;
    if (match == NULL || world == NULL || fighter1 == NULL || fighter2 == NULL ||
        player1_entity.index == player2_entity.index) {
        return POTREBY_INVALID_ARGUMENT;
    }
    if (world->initialized != 1U || world->struct_size != (uint32_t)sizeof(*world) ||
        world->abi_major != DAK_GAME_ENGINE_ABI_MAJOR) {
        return POTREBY_ABI_MISMATCH;
    }
    if (player1_entity.world_generation != world->world_generation ||
        player2_entity.world_generation != world->world_generation) {
        return POTREBY_WORLD_MISMATCH;
    }
    if (dak_game_entity_get_transform(world, player1_entity, &transform) != DAK_GAME_OK ||
        dak_game_entity_get_transform(world, player2_entity, &transform) != DAK_GAME_OK) {
        return POTREBY_STALE_ENTITY;
    }

    memset(match, 0, sizeof(*match));
    match->struct_size = (uint32_t)sizeof(*match);
    match->abi_major = POTREBY_COMBAT_ABI_MAJOR;
    match->abi_minor = POTREBY_COMBAT_ABI_MINOR;
    match->initialized = 1U;
    match->round_index = 1U;
    match->round_ticks_remaining = POTREBY_ROUND_SECONDS * POTREBY_COMBAT_TICK_HZ;
    match->world_generation = world->world_generation;
    match->last_engine_tick = world->tick_index;
    fighter_state_init(&match->player1, player1_entity, fighter1);
    fighter_state_init(&match->player2, player2_entity, fighter2);
    return POTREBY_OK;
}

static void fighter_tick(
    PotrebyFighterState *fighter,
    uint32_t input_action,
    AttackIntent *intent,
    uint32_t *started
) {
    const PotrebyMoveDefinition *move;
    memset(intent, 0, sizeof(*intent));
    *started = 0U;

    if (fighter->combo_age_ticks < UINT32_MAX) ++fighter->combo_age_ticks;
    if (fighter->combo_age_ticks > POTREBY_COMBO_WINDOW_TICKS) {
        fighter->combo_hits = 0U;
    }

    fighter->guarding = 0U;
    if (fighter->hitstun_ticks > 0U) {
        --fighter->hitstun_ticks;
        fighter->active_move = POTREBY_ACTION_NEUTRAL;
        fighter->move_frame = 0U;
        return;
    }

    if (fighter->active_move != POTREBY_ACTION_NEUTRAL) {
        move = move_definition(fighter->archetype, fighter->active_move);
        if (move == NULL) {
            fighter->active_move = POTREBY_ACTION_NEUTRAL;
            fighter->move_frame = 0U;
            return;
        }
        ++fighter->move_frame;
        if (fighter->move_connected == 0U &&
            fighter->move_frame >= (uint32_t)move->startup_ticks &&
            fighter->move_frame < (uint32_t)move->startup_ticks + (uint32_t)move->active_ticks) {
            intent->present = 1U;
            intent->action = fighter->active_move;
            intent->damage = move->damage;
            intent->range_q16 = move->range_q16;
            intent->repeat_count = fighter->repeat_count;
            fighter->move_connected = 1U;
        }
        if (fighter->move_frame >= move_total_ticks(move)) {
            fighter->active_move = POTREBY_ACTION_NEUTRAL;
            fighter->move_frame = 0U;
            fighter->move_connected = 0U;
        }
        return;
    }

    if (input_action == POTREBY_ACTION_GUARD) {
        fighter->guarding = 1U;
        fighter->stamina += 2;
        if (fighter->stamina > (int32_t)FIGHTERS[fighter->archetype].max_stamina) {
            fighter->stamina = (int32_t)FIGHTERS[fighter->archetype].max_stamina;
        }
        fighter->last_action = POTREBY_ACTION_GUARD;
        fighter->repeat_count = 0U;
        return;
    }

    if (input_action == POTREBY_ACTION_NEUTRAL) {
        fighter->stamina += 1;
        if (fighter->stamina > (int32_t)FIGHTERS[fighter->archetype].max_stamina) {
            fighter->stamina = (int32_t)FIGHTERS[fighter->archetype].max_stamina;
        }
        fighter->last_action = POTREBY_ACTION_NEUTRAL;
        fighter->repeat_count = 0U;
        return;
    }

    move = move_definition(fighter->archetype, input_action);
    if (move == NULL || fighter->stamina < (int32_t)move->stamina_cost) return;
    fighter->stamina -= (int32_t)move->stamina_cost;

    if (fighter->last_action == input_action) {
        if (fighter->repeat_count < UINT8_MAX) ++fighter->repeat_count;
    } else {
        fighter->repeat_count = 1U;
    }
    fighter->last_action = input_action;
    fighter->active_move = input_action;
    fighter->move_frame = 0U;
    fighter->move_connected = 0U;
    *started = 1U;
}

static uint32_t scaled_damage(
    const PotrebyFighterState *attacker,
    const PotrebyFighterState *defender,
    const AttackIntent *intent,
    int32_t attacker_x,
    int32_t defender_x,
    int32_t attacker_y,
    int32_t defender_y,
    uint32_t *blocked_out
) {
    uint32_t damage;
    uint32_t combo_scale = 100U;
    uint32_t heat_steps;
    uint32_t heat_scale;
    int32_t vertical_distance;
    int32_t horizontal_distance;

    *blocked_out = 0U;
    if (intent->present == 0U) return 0U;

    horizontal_distance = abs_diff_i32(attacker_x, defender_x);
    vertical_distance = abs_diff_i32(attacker_y, defender_y);
    if (horizontal_distance > intent->range_q16 ||
        vertical_distance > DAK_GAME_ENGINE_Q16_ONE / 2) {
        return 0U;
    }

    if (attacker->combo_hits == 1U) combo_scale = 85U;
    else if (attacker->combo_hits == 2U) combo_scale = 70U;
    else if (attacker->combo_hits >= 3U) combo_scale = 60U;

    heat_steps = intent->repeat_count > 3U ? intent->repeat_count - 3U : 0U;
    if (heat_steps > 3U) heat_steps = 3U;
    heat_scale = 100U - heat_steps * 15U;
    damage = (uint32_t)intent->damage;
    damage = (damage * combo_scale) / 100U;
    damage = (damage * heat_scale) / 100U;
    if (damage == 0U) damage = 1U;

    if (defender->guarding != 0U && defender->stamina >= 8) {
        damage /= 5U;
        if (damage == 0U) damage = 1U;
        *blocked_out = 1U;
    }
    return damage;
}

static void apply_hit(
    PotrebyFighterState *attacker,
    PotrebyFighterState *defender,
    uint32_t damage,
    uint32_t blocked
) {
    if (damage == 0U) return;

    if (defender->guarding != 0U && blocked != 0U) {
        defender->stamina -= 8;
        defender->hitstun_ticks = 3U;
    } else {
        defender->hitstun_ticks = 10U;
    }
    if (defender->health <= (int32_t)damage) defender->health = 0;
    else defender->health -= (int32_t)damage;

    if (attacker->combo_hits < UINT32_MAX) ++attacker->combo_hits;
    attacker->combo_age_ticks = 0U;
}

static void report_update(
    PotrebyStepReport *report,
    const PotrebyMatch *match
) {
    report->struct_size = (uint32_t)sizeof(*report);
    report->tick_index = match->last_engine_tick;
    report->round_ticks_remaining = match->round_ticks_remaining;
    report->rounds_p1 = match->rounds_p1;
    report->rounds_p2 = match->rounds_p2;
    report->winner = match->winner;
    report->p1_health = match->player1.health;
    report->p2_health = match->player2.health;
    report->p1_stamina = match->player1.stamina;
    report->p2_stamina = match->player2.stamina;
}

static void finish_round(PotrebyMatch *match) {
    match->round_over = 1U;
    if (match->player1.health > match->player2.health) match->winner = 1U;
    else if (match->player2.health > match->player1.health) match->winner = 2U;
    else if (match->player1.health == 0 && match->player2.health > 0) match->winner = 2U;
    else if (match->player2.health == 0 && match->player1.health > 0) match->winner = 1U;
    else match->winner = 0U;

    if (match->winner == 1U) ++match->rounds_p1;
    else if (match->winner == 2U) ++match->rounds_p2;
    if (match->rounds_p1 >= POTREBY_ROUNDS_TO_WIN ||
        match->rounds_p2 >= POTREBY_ROUNDS_TO_WIN) {
        match->match_over = 1U;
    }
}

PotrebyStatus potreby_match_step(
    PotrebyMatch *match,
    const DakGameWorld *world,
    PotrebyInput player1_input,
    PotrebyInput player2_input,
    PotrebyStepReport *report_out
) {
    PotrebyMatch next;
    DakGameTransform p1_transform;
    DakGameTransform p2_transform;
    AttackIntent p1_intent;
    AttackIntent p2_intent;
    uint32_t p1_started;
    uint32_t p2_started;
    uint32_t blocked_to_p1;
    uint32_t blocked_to_p2;
    uint32_t damage_to_p1;
    uint32_t damage_to_p2;
    if (!match_valid(match) || world == NULL || report_out == NULL ||
        player1_input.reserved != 0U || player2_input.reserved != 0U ||
        player1_input.action > POTREBY_ACTION_GUARD ||
        player2_input.action > POTREBY_ACTION_GUARD) {
        return POTREBY_INVALID_ARGUMENT;
    }
    if (match->match_over != 0U) return POTREBY_MATCH_OVER;
    if (match->round_over != 0U) return POTREBY_ROUND_OVER;
    if (world->initialized != 1U || world->world_generation != match->world_generation) {
        return POTREBY_WORLD_MISMATCH;
    }
    if (match->last_engine_tick == UINT64_MAX ||
        world->tick_index != match->last_engine_tick + 1U) {
        return POTREBY_TICK_ORDER;
    }
    if (dak_game_entity_get_transform(world, match->player1.entity, &p1_transform) != DAK_GAME_OK ||
        dak_game_entity_get_transform(world, match->player2.entity, &p2_transform) != DAK_GAME_OK) {
        return POTREBY_STALE_ENTITY;
    }

    next = *match;
    memset(report_out, 0, sizeof(*report_out));
    fighter_tick(&next.player1, player1_input.action, &p1_intent, &p1_started);
    fighter_tick(&next.player2, player2_input.action, &p2_intent, &p2_started);

    if (p1_started != 0U) report_out->flags |= POTREBY_REPORT_P1_STARTED;
    if (p2_started != 0U) report_out->flags |= POTREBY_REPORT_P2_STARTED;

    damage_to_p2 = scaled_damage(&next.player1, &next.player2, &p1_intent,
        p1_transform.x_q16, p2_transform.x_q16,
        p1_transform.y_q16, p2_transform.y_q16, &blocked_to_p2);
    damage_to_p1 = scaled_damage(&next.player2, &next.player1, &p2_intent,
        p2_transform.x_q16, p1_transform.x_q16,
        p2_transform.y_q16, p1_transform.y_q16, &blocked_to_p1);

    /* Both hits are calculated before either result mutates health. */
    apply_hit(&next.player1, &next.player2, damage_to_p2, blocked_to_p2);
    apply_hit(&next.player2, &next.player1, damage_to_p1, blocked_to_p1);

    if (damage_to_p2 != 0U) {
        report_out->flags |= POTREBY_REPORT_P1_HIT;
        if (blocked_to_p2 != 0U) report_out->flags |= POTREBY_REPORT_P1_BLOCKED;
    } else if (p1_intent.present != 0U) {
        report_out->flags |= POTREBY_REPORT_P1_WHIFF;
    }
    if (damage_to_p1 != 0U) {
        report_out->flags |= POTREBY_REPORT_P2_HIT;
        if (blocked_to_p1 != 0U) report_out->flags |= POTREBY_REPORT_P2_BLOCKED;
    } else if (p2_intent.present != 0U) {
        report_out->flags |= POTREBY_REPORT_P2_WHIFF;
    }
    report_out->damage_to_p1 = damage_to_p1;
    report_out->damage_to_p2 = damage_to_p2;

    next.last_engine_tick = world->tick_index;
    if (next.round_ticks_remaining > 0U) --next.round_ticks_remaining;
    if (next.player1.health == 0 || next.player2.health == 0 ||
        next.round_ticks_remaining == 0U) {
        finish_round(&next);
        report_out->flags |= POTREBY_REPORT_ROUND_ENDED;
        if (next.match_over != 0U) report_out->flags |= POTREBY_REPORT_MATCH_ENDED;
    }
    report_update(report_out, &next);
    *match = next;
    return POTREBY_OK;
}

PotrebyStatus potreby_match_next_round(PotrebyMatch *match) {
    const PotrebyFighterDefinition *fighter1;
    const PotrebyFighterDefinition *fighter2;
    if (!match_valid(match)) return POTREBY_INVALID_ARGUMENT;
    if (match->match_over != 0U) return POTREBY_MATCH_OVER;
    if (match->round_over == 0U) return POTREBY_INVALID_ARGUMENT;
    fighter1 = &FIGHTERS[match->player1.archetype];
    fighter2 = &FIGHTERS[match->player2.archetype];
    fighter_state_init(&match->player1, match->player1.entity, fighter1);
    fighter_state_init(&match->player2, match->player2.entity, fighter2);
    ++match->round_index;
    match->round_ticks_remaining = POTREBY_ROUND_SECONDS * POTREBY_COMBAT_TICK_HZ;
    match->round_over = 0U;
    match->winner = 0U;
    return POTREBY_OK;
}
