#include "dak/game/potreby_combat.h"
#include "dak/game/potreby_scene.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

/* Original Potreby identities and move data. Ranges are Q16.16 world units. */
static const PotrebyFighterDefinition FIGHTERS[POTREBY_ARCHETYPE_COUNT] = {
 {1001U,POTREBY_IVAN,"Ivan","Momentum Striker",1000U,112U,
  {2U,7U,7U,56U,88474},{5U,12U,14U,92U,101581},{3U,18U,26U,128U,121242}},
 {1002U,POTREBY_MORA,"Mora","Counter Trickster",985U,120U,
  {3U,8U,7U,52U,101581},{5U,11U,14U,86U,111411},{4U,18U,25U,122U,144179}}
};

typedef struct PotrebyIntent {
    uint32_t present, damage, heat;
    int32_t range_q16;
} PotrebyIntent;

static int32_t abs_diff(int32_t a, int32_t b) {
    int64_t d = (int64_t)a - (int64_t)b;
    if (d < 0) d = -d;
    return d > INT32_MAX ? INT32_MAX : (int32_t)d;
}

static const PotrebyMoveDefinition *move_for(uint32_t archetype, uint32_t action) {
    const PotrebyFighterDefinition *f;
    if (archetype >= POTREBY_ARCHETYPE_COUNT) return NULL;
    f = &FIGHTERS[archetype];
    if (action == POTREBY_LIGHT) return &f->light;
    if (action == POTREBY_HEAVY) return &f->heavy;
    if (action == POTREBY_SPECIAL) return &f->special;
    return NULL;
}

static int match_valid(const PotrebyMatch *m) {
    return m != NULL && m->struct_size == (uint32_t)sizeof(*m) &&
        m->abi_major == POTREBY_COMBAT_ABI_MAJOR &&
        m->abi_minor <= POTREBY_COMBAT_ABI_MINOR && m->initialized == 1U &&
        m->world_generation != 0U &&
        m->chaos_seed != 0U && m->chaos_rng_state != 0U &&
        m->chaos_chain_length <= POTREBY_CHAOS_CHAIN_MAX &&
        m->chaos_chain_cursor <= m->chaos_chain_length &&
        m->player1.archetype < POTREBY_ARCHETYPE_COUNT &&
        m->player2.archetype < POTREBY_ARCHETYPE_COUNT;
}

static void fighter_reset(PotrebyFighterState *s, DakGameEntity entity, uint32_t archetype) {
    memset(s, 0, sizeof(*s));
    s->entity = entity;
    s->archetype = archetype;
    s->health = (int32_t)FIGHTERS[archetype].max_health;
    s->stamina = (int32_t)FIGHTERS[archetype].max_stamina;
    s->last_action = POTREBY_NEUTRAL;
}

const char *potreby_status_name(PotrebyStatus s) {
    switch (s) {
        case POTREBY_OK: return "ok";
        case POTREBY_INVALID_ARGUMENT: return "invalid argument";
        case POTREBY_ABI_MISMATCH: return "ABI mismatch";
        case POTREBY_WORLD_MISMATCH: return "world generation mismatch";
        case POTREBY_STALE_ENTITY: return "stale fighter handle";
        case POTREBY_TICK_ORDER: return "world tick must advance exactly once";
        case POTREBY_ROUND_OVER: return "round over";
        case POTREBY_MATCH_OVER: return "match over";
        case POTREBY_ENGINE_ERROR: return "shared game engine error";
        default: return "unknown Potreby status";
    }
}

uint32_t potreby_fighter_count(void) { return (uint32_t)POTREBY_ARCHETYPE_COUNT; }

const PotrebyFighterDefinition *potreby_fighter_at(uint32_t i) {
    return i < POTREBY_ARCHETYPE_COUNT ? &FIGHTERS[i] : NULL;
}

const PotrebyFighterDefinition *potreby_fighter_by_id(uint32_t id) {
    uint32_t i;
    for (i = 0U; i < POTREBY_ARCHETYPE_COUNT; ++i)
        if (FIGHTERS[i].id == id) return &FIGHTERS[i];
    return NULL;
}

PotrebyStatus potreby_match_init_seeded(
    PotrebyMatch *m, const DakGameWorld *w, DakGameEntity p1, uint32_t f1_id,
    DakGameEntity p2, uint32_t f2_id, uint64_t scene_seed
) {
    const PotrebyFighterDefinition *f1 = potreby_fighter_by_id(f1_id);
    const PotrebyFighterDefinition *f2 = potreby_fighter_by_id(f2_id);
    DakGameTransform t;
    if (m == NULL || w == NULL || f1 == NULL || f2 == NULL || scene_seed == 0U ||
        (p1.index == p2.index && p1.generation == p2.generation)) return POTREBY_INVALID_ARGUMENT;
    if (w->initialized != 1U || w->struct_size != (uint32_t)sizeof(*w) ||
        w->abi_major != DAK_GAME_ENGINE_ABI_MAJOR || w->abi_minor > DAK_GAME_ENGINE_ABI_MINOR)
        return POTREBY_ABI_MISMATCH;
    if (p1.world_generation != w->world_generation || p2.world_generation != w->world_generation)
        return POTREBY_WORLD_MISMATCH;
    if (dak_game_entity_get_transform(w, p1, &t) != DAK_GAME_OK ||
        dak_game_entity_get_transform(w, p2, &t) != DAK_GAME_OK) return POTREBY_STALE_ENTITY;

    memset(m, 0, sizeof(*m));
    m->struct_size = (uint32_t)sizeof(*m);
    m->abi_major = POTREBY_COMBAT_ABI_MAJOR;
    m->abi_minor = POTREBY_COMBAT_ABI_MINOR;
    m->initialized = 1U;
    m->round_index = 1U;
    m->round_ticks_remaining = POTREBY_ROUND_SECONDS * POTREBY_COMBAT_TICK_HZ;
    m->world_generation = w->world_generation;
    m->last_engine_tick = w->tick_index;
    fighter_reset(&m->player1, p1, f1->archetype);
    fighter_reset(&m->player2, p2, f2->archetype);
    potreby_scene_reset(m, scene_seed);
    return POTREBY_OK;
}

PotrebyStatus potreby_match_init(
    PotrebyMatch *m, const DakGameWorld *w, DakGameEntity p1, uint32_t f1_id,
    DakGameEntity p2, uint32_t f2_id
) {
    uint64_t seed = UINT64_C(0x9E3779B97F4A7C15);
    if (w != NULL) {
        seed ^= w->world_generation * UINT64_C(0xD6E8FEB86659FD93);
        seed ^= ((uint64_t)p1.index << 32U) | (uint64_t)p1.generation;
        seed ^= ((uint64_t)p2.index << 32U) | (uint64_t)p2.generation;
        seed ^= ((uint64_t)f1_id << 32U) | (uint64_t)f2_id;
    }
    if (seed == 0U) seed = UINT64_C(1);
    return potreby_match_init_seeded(m, w, p1, f1_id, p2, f2_id, seed);
}

static int input_valid(PotrebyInput i) {
    return i.reserved == 0U && i.action <= POTREBY_GUARD;
}

/* One admitted action is resolved once; repeated same-button chains lose damage. */
static void fighter_tick(PotrebyFighterState *s, PotrebyInput in,
                         PotrebyIntent *intent, uint32_t *started) {
    const PotrebyMoveDefinition *move;
    const PotrebyFighterDefinition *f = &FIGHTERS[s->archetype];
    memset(intent, 0, sizeof(*intent));
    *started = 0U;
    s->guarding = 0U;

    if (s->hitstun_ticks > 0U) {
        --s->hitstun_ticks;
        return;
    }

    if (s->pending_action != POTREBY_NEUTRAL) {
        move = move_for(s->archetype, s->pending_action);
        if (move == NULL) {
            s->pending_action = POTREBY_NEUTRAL;
            s->startup_left = 0U;
            return;
        }
        if (s->startup_left > 0U) --s->startup_left;
        if (s->startup_left == 0U) {
            intent->present = 1U;
            intent->damage = move->damage;
            intent->range_q16 = move->range_q16;
            intent->heat = s->repeat_count > 3U ? (uint32_t)(s->repeat_count - 3U) : 0U;
            if (intent->heat > 3U) intent->heat = 3U;
            s->pending_action = POTREBY_NEUTRAL;
            s->recovery_left = move->recovery_ticks;
        }
        return;
    }

    if (s->recovery_left > 0U) {
        --s->recovery_left;
        return;
    }
    if (in.action == POTREBY_GUARD) {
        s->guarding = 1U;
        s->stamina += 2;
        if (s->stamina > (int32_t)f->max_stamina) s->stamina = (int32_t)f->max_stamina;
        s->last_action = POTREBY_GUARD;
        s->repeat_count = 0U;
        return;
    }
    if (in.action == POTREBY_NEUTRAL) {
        s->stamina += 1;
        if (s->stamina > (int32_t)f->max_stamina) s->stamina = (int32_t)f->max_stamina;
        s->last_action = POTREBY_NEUTRAL;
        s->repeat_count = 0U;
        if (s->combo_age_ticks < UINT32_MAX) ++s->combo_age_ticks;
        if (s->combo_age_ticks > POTREBY_COMBO_WINDOW_TICKS) s->combo_hits = 0U;
        return;
    }

    move = move_for(s->archetype, in.action);
    if (move == NULL || s->stamina < (int32_t)move->stamina_cost) return;
    s->stamina -= (int32_t)move->stamina_cost;
    if (s->last_action == in.action && s->repeat_count < UINT8_MAX)
        ++s->repeat_count;
    else s->repeat_count = 1U;
    s->last_action = in.action;
    s->pending_action = in.action;
    s->startup_left = move->startup_ticks;
    *started = 1U;
}

static uint32_t resolve_damage(const PotrebyFighterState *attacker,
                               PotrebyFighterState *defender,
                               const PotrebyIntent *intent,
                               const DakGameTransform *a,
                               const DakGameTransform *d,
                               uint32_t *blocked) {
    uint32_t damage, combo_scale = 100U, heat_scale;
    *blocked = 0U;
    if (intent->present == 0U ||
        abs_diff(a->x_q16, d->x_q16) > intent->range_q16 ||
        abs_diff(a->y_q16, d->y_q16) > DAK_GAME_ENGINE_Q16_ONE / 2) return 0U;
    if (attacker->combo_hits == 1U) combo_scale = 85U;
    else if (attacker->combo_hits == 2U) combo_scale = 70U;
    else if (attacker->combo_hits >= 3U) combo_scale = 60U;
    heat_scale = 100U - intent->heat * 15U;
    damage = ((uint32_t)intent->damage * combo_scale) / 100U;
    damage = (damage * heat_scale) / 100U;
    if (damage == 0U) damage = 1U;
    if (defender->guarding != 0U && defender->stamina >= 6) {
        damage /= 5U;
        if (damage == 0U) damage = 1U;
        defender->stamina -= 6;
        *blocked = 1U;
    }
    return damage;
}

static void apply_hit(PotrebyFighterState *attacker, PotrebyFighterState *defender,
                      uint32_t damage, uint32_t blocked) {
    if (damage == 0U) return;
    defender->health = defender->health <= (int32_t)damage ? 0 : defender->health - (int32_t)damage;
    defender->hitstun_ticks = blocked != 0U ? 3U : 9U;
    if (attacker->combo_hits < POTREBY_CHAOS_CHAIN_MAX) ++attacker->combo_hits;
    attacker->combo_age_ticks = 0U;
}

static void finish_round(PotrebyMatch *m) {
    m->round_over = 1U;
    if (m->player1.health > m->player2.health) m->winner = 1U;
    else if (m->player2.health > m->player1.health) m->winner = 2U;
    else m->winner = 0U;
    if (m->winner == 1U) ++m->rounds_p1;
    if (m->winner == 2U) ++m->rounds_p2;
    if (m->rounds_p1 >= POTREBY_ROUNDS_TO_WIN || m->rounds_p2 >= POTREBY_ROUNDS_TO_WIN)
        m->match_over = 1U;
}

PotrebyStatus potreby_match_step(PotrebyMatch *m, DakGameWorld *w,
                                 PotrebyInput in1, PotrebyInput in2,
                                 PotrebyStepReport *out) {
    PotrebyMatch next;
    DakGameTransform t1, t2, original_t1, original_t2;
    PotrebyIntent a1, a2;
    PotrebySceneDamage scene_damage;
    uint32_t started1, started2, blocked1, blocked2, damage1, damage2;
    if (!match_valid(m) || w == NULL || out == NULL || !input_valid(in1) || !input_valid(in2))
        return POTREBY_INVALID_ARGUMENT;
    if (m->match_over != 0U) return POTREBY_MATCH_OVER;
    if (m->round_over != 0U) return POTREBY_ROUND_OVER;
    if (w->initialized != 1U || w->world_generation != m->world_generation)
        return POTREBY_WORLD_MISMATCH;
    if (m->last_engine_tick == UINT64_MAX || w->tick_index != m->last_engine_tick + 1U)
        return POTREBY_TICK_ORDER;
    if (dak_game_entity_get_transform(w, m->player1.entity, &t1) != DAK_GAME_OK ||
        dak_game_entity_get_transform(w, m->player2.entity, &t2) != DAK_GAME_OK)
        return POTREBY_STALE_ENTITY;
    original_t1 = t1;
    original_t2 = t2;

    next = *m;
    memset(out, 0, sizeof(*out));
    fighter_tick(&next.player1, in1, &a1, &started1);
    fighter_tick(&next.player2, in2, &a2, &started2);
    potreby_scene_step(&next, &t1, &t2, w->tick_index, out, &scene_damage);
    if (dak_game_entity_set_transform(w, next.player1.entity, &t1) != DAK_GAME_OK)
        return POTREBY_ENGINE_ERROR;
    if (dak_game_entity_set_transform(w, next.player2.entity, &t2) != DAK_GAME_OK) {
        (void)dak_game_entity_set_transform(w, next.player1.entity, &original_t1);
        return POTREBY_ENGINE_ERROR;
    }
    if (started1 != 0U) out->flags |= POTREBY_P1_STARTED;
    if (started2 != 0U) out->flags |= POTREBY_P2_STARTED;

    /* Both contacts are evaluated before either fighter loses health. */
    damage2 = resolve_damage(&next.player1, &next.player2, &a1, &t1, &t2, &blocked2);
    damage1 = resolve_damage(&next.player2, &next.player1, &a2, &t2, &t1, &blocked1);
    apply_hit(&next.player1, &next.player2, damage2, blocked2);
    apply_hit(&next.player2, &next.player1, damage1, blocked1);
    if (scene_damage.damage_to_p1 != 0U) {
        apply_hit(&next.player2, &next.player1, scene_damage.damage_to_p1,
                  scene_damage.blocked_to_p1);
        damage1 += scene_damage.damage_to_p1;
        out->flags |= POTREBY_P2_SCENE_HIT;
        if (scene_damage.blocked_to_p1 != 0U) out->flags |= POTREBY_P2_BLOCKED;
    }
    if (scene_damage.damage_to_p2 != 0U) {
        apply_hit(&next.player1, &next.player2, scene_damage.damage_to_p2,
                  scene_damage.blocked_to_p2);
        damage2 += scene_damage.damage_to_p2;
        out->flags |= POTREBY_P1_SCENE_HIT;
        if (scene_damage.blocked_to_p2 != 0U) out->flags |= POTREBY_P1_BLOCKED;
    }

    if (damage2 != 0U) {
        out->flags |= POTREBY_P1_HIT;
        if (blocked2 != 0U) out->flags |= POTREBY_P1_BLOCKED;
    } else if (a1.present != 0U) out->flags |= POTREBY_P1_WHIFF;
    if (damage1 != 0U) {
        out->flags |= POTREBY_P2_HIT;
        if (blocked1 != 0U) out->flags |= POTREBY_P2_BLOCKED;
    } else if (a2.present != 0U) out->flags |= POTREBY_P2_WHIFF;

    next.last_engine_tick = w->tick_index;
    if (next.round_ticks_remaining > 0U) --next.round_ticks_remaining;
    if (next.player1.health == 0 || next.player2.health == 0 || next.round_ticks_remaining == 0U) {
        finish_round(&next);
        out->flags |= POTREBY_ROUND_ENDED;
        if (next.match_over != 0U) out->flags |= POTREBY_MATCH_ENDED;
    }
    out->struct_size = (uint32_t)sizeof(*out);
    out->tick_index = next.last_engine_tick;
    out->round_ticks_remaining = next.round_ticks_remaining;
    out->rounds_p1 = next.rounds_p1;
    out->rounds_p2 = next.rounds_p2;
    out->winner = next.winner;
    out->p1_health = next.player1.health;
    out->p2_health = next.player2.health;
    out->p1_stamina = next.player1.stamina;
    out->p2_stamina = next.player2.stamina;
    out->damage_to_p1 = damage1;
    out->damage_to_p2 = damage2;
    *m = next;
    return POTREBY_OK;
}

PotrebyStatus potreby_match_next_round(PotrebyMatch *m) {
    DakGameEntity e1, e2;
    uint32_t a1, a2;
    if (!match_valid(m)) return POTREBY_INVALID_ARGUMENT;
    if (m->match_over != 0U) return POTREBY_MATCH_OVER;
    if (m->round_over == 0U) return POTREBY_INVALID_ARGUMENT;
    e1 = m->player1.entity; e2 = m->player2.entity;
    a1 = m->player1.archetype; a2 = m->player2.archetype;
    fighter_reset(&m->player1, e1, a1);
    fighter_reset(&m->player2, e2, a2);
    ++m->round_index;
    m->round_ticks_remaining = POTREBY_ROUND_SECONDS * POTREBY_COMBAT_TICK_HZ;
    m->round_over = 0U;
    m->winner = 0U;
    potreby_scene_reset(m, m->chaos_seed +
        UINT64_C(0x9E3779B97F4A7C15) + (uint64_t)m->round_index);
    return POTREBY_OK;
}
