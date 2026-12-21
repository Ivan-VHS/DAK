#include "dak/game/potreby_scene.h"

#include <limits.h>
#include <string.h>

#define SCENE_ONE DAK_GAME_ENGINE_Q16_ONE
#define SCENE_ARENA_LIMIT ((SCENE_ONE * 45) / 10)
#define SCENE_CENTER_ZONE ((SCENE_ONE * 10) / 10)
#define SCENE_PROP_RANGE ((SCENE_ONE * 34) / 10)

static uint32_t scene_random(PotrebyMatch *match) {
    uint64_t value = match->chaos_rng_state;
    if (value == 0U) value = match->chaos_seed != 0U ? match->chaos_seed : UINT64_C(1);
    value ^= value >> 12U;
    value ^= value << 25U;
    value ^= value >> 27U;
    match->chaos_rng_state = value;
    return (uint32_t)((value * UINT64_C(2685821657736338717)) >> 32U);
}

static int32_t scene_add_i32(int32_t value, int64_t delta) {
    int64_t result = (int64_t)value + delta;
    if (result > INT32_MAX) return INT32_MAX;
    if (result < INT32_MIN) return INT32_MIN;
    return (int32_t)result;
}

static int32_t scene_abs_diff(int32_t left, int32_t right) {
    int64_t difference = (int64_t)left - (int64_t)right;
    if (difference < 0) difference = -difference;
    return difference > INT32_MAX ? INT32_MAX : (int32_t)difference;
}

static void scene_emit(
    PotrebyMatch *match, PotrebyStepReport *report, uint64_t tick,
    uint32_t kind, uint32_t actor, uint32_t target, uint32_t object_id,
    int32_t x, int32_t y, uint32_t damage, uint32_t flags
) {
    PotrebySceneEvent *event;
    if (report->scene_event_count >= POTREBY_SCENE_MAX_EVENTS) {
        if (report->scene_events_dropped < UINT32_MAX) ++report->scene_events_dropped;
        report->flags |= POTREBY_SCENE_EVENTS_DROPPED;
        return;
    }
    event = &report->scene_events[report->scene_event_count++];
    memset(event, 0, sizeof(*event));
    event->kind = kind;
    event->actor = actor;
    event->target = target;
    event->object_id = object_id;
    if (kind >= POTREBY_SCENE_EVENT_PROP_IMPACT) {
        /* Physics follow-through is a tick event, not a numbered chain beat. */
        event->chain_index = 0U;
        event->chain_length = 0U;
    } else {
        event->chain_index = match->chaos_chain_active != 0U &&
            match->chaos_chain_cursor < match->chaos_chain_length ?
            match->chaos_chain_cursor + 1U : 0U;
        event->chain_length = match->chaos_chain_active != 0U ?
            match->chaos_chain_length : 0U;
    }
    event->damage = damage;
    event->flags = flags;
    event->x_q16 = x;
    event->y_q16 = y;
    event->tick_index = tick;
}

static void scene_start_chain(PotrebyMatch *match) {
    uint32_t index;
    uint32_t length = POTREBY_CHAOS_CHAIN_MIN +
        scene_random(match) % (POTREBY_CHAOS_CHAIN_MAX - POTREBY_CHAOS_CHAIN_MIN + 1U);

    match->chaos_chain_length = length;
    match->chaos_chain_cursor = 0U;
    match->chaos_chain_delay = 0U;
    match->chaos_chain_owner = 1U + (scene_random(match) & 1U);
    match->chaos_chain_active = 1U;

    /* Every scene is grounded by movement, a linked strike and a prop beat. */
    match->chaos_chain_actions[0] = POTREBY_SCENE_DASH +
        (scene_random(match) % 4U);
    match->chaos_chain_actions[1] = POTREBY_SCENE_CHAIN_STRIKE;
    match->chaos_chain_actions[2] = POTREBY_SCENE_THROW_PROP;
    if (length >= 4U) match->chaos_chain_actions[3] = POTREBY_SCENE_LUCKY_STRIKE;
    if (length >= 5U) match->chaos_chain_actions[4] = POTREBY_SCENE_ZONE_REBOUND;
    for (index = 5U; index < length; ++index) {
        match->chaos_chain_actions[index] = 1U + (scene_random(match) % 8U);
    }
    for (; index < POTREBY_CHAOS_CHAIN_MAX; ++index) {
        match->chaos_chain_actions[index] = POTREBY_SCENE_DASH;
    }
}

void potreby_scene_reset(PotrebyMatch *match, uint64_t seed) {
    uint32_t index;
    if (match == NULL) return;
    if (seed == 0U) seed = UINT64_C(0x9E3779B97F4A7C15);

    match->chaos_seed = seed;
    match->chaos_rng_state = seed;
    match->chaos_cooldown_ticks = 0U;
    match->chaos_chain_length = 0U;
    match->chaos_chain_cursor = 0U;
    match->chaos_chain_delay = 0U;
    match->chaos_chain_owner = 0U;
    match->chaos_chain_active = 0U;
    match->chaos_reserved = 0U;
    memset(match->chaos_chain_actions, 0, sizeof(match->chaos_chain_actions));
    memset(match->props, 0, sizeof(match->props));

    for (index = 0U; index < POTREBY_SCENE_PROP_COUNT; ++index) {
        PotrebySceneProp *prop = &match->props[index];
        prop->object_id = index + 1U;
        prop->kind = index == 0U ? 1U : 2U; /* barrel / folding sign */
        prop->available = 1U;
        prop->spawn_x_q16 = index == 0U ?
            -(SCENE_ONE * 24) / 10 : (SCENE_ONE * 24) / 10;
        prop->spawn_y_q16 = 0;
        prop->x_q16 = prop->spawn_x_q16;
        prop->y_q16 = prop->spawn_y_q16;
    }
}

static int scene_nearest_prop(const PotrebyMatch *match, int32_t x) {
    uint32_t index;
    int found = -1;
    int32_t best = INT32_MAX;

    for (index = 0U; index < POTREBY_SCENE_PROP_COUNT; ++index) {
        const PotrebySceneProp *prop = &match->props[index];
        int32_t distance;
        if (prop->available == 0U || prop->in_flight != 0U) continue;
        distance = scene_abs_diff(prop->x_q16, x);
        if (distance < best && distance <= SCENE_PROP_RANGE) {
            best = distance;
            found = (int)index;
        }
    }
    return found;
}

static void scene_damage_add(uint32_t *current, uint32_t amount) {
    if (UINT32_MAX - *current < amount) *current = UINT32_MAX;
    else *current += amount;
}

static void scene_strike(
    PotrebyMatch *match, uint32_t actor_index, uint32_t action,
    const DakGameTransform *actor_transform,
    const DakGameTransform *target_transform,
    PotrebyFighterState *defender, uint64_t tick,
    PotrebyStepReport *report, PotrebySceneDamage *damage
) {
    uint32_t roll = scene_random(match);
    uint32_t lucky = action == POTREBY_SCENE_LUCKY_STRIKE;
    uint32_t chance = lucky != 0U ? 42U : 88U;
    uint32_t flags = POTREBY_SCENE_MISS;
    uint32_t amount = 0U;
    uint32_t blocked = 0U;
    uint32_t target_index = actor_index == 1U ? 2U : 1U;
    int in_range =
        scene_abs_diff(actor_transform->x_q16, target_transform->x_q16) <=
            (SCENE_ONE * 18) / 10 &&
        scene_abs_diff(actor_transform->y_q16, target_transform->y_q16) <= SCENE_ONE;

    if (in_range != 0 && roll % 100U < chance) {
        amount = lucky != 0U ? 24U + ((roll >> 8U) % 18U) :
            12U + ((roll >> 8U) % 15U);
        flags = POTREBY_SCENE_HIT;
        if (defender->guarding != 0U && defender->stamina >= 6 &&
            (lucky == 0U || roll % 7U != 0U)) {
            amount /= 5U;
            if (amount == 0U) amount = 1U;
            defender->stamina -= 6;
            blocked = 1U;
            flags |= POTREBY_SCENE_BLOCKED;
        } else if (lucky != 0U) {
            flags |= POTREBY_SCENE_CRITICAL;
        }
        if (target_index == 1U) {
            scene_damage_add(&damage->damage_to_p1, amount);
            damage->blocked_to_p1 = blocked;
        } else {
            scene_damage_add(&damage->damage_to_p2, amount);
            damage->blocked_to_p2 = blocked;
        }
    }

    scene_emit(match, report, tick, action, actor_index, target_index, 0U,
        actor_transform->x_q16, actor_transform->y_q16, amount, flags);
}

static void scene_throw_prop(
    PotrebyMatch *match, uint32_t actor_index,
    const DakGameTransform *actor_transform,
    const DakGameTransform *target_transform,
    uint64_t tick, PotrebyStepReport *report
) {
    int prop_index = scene_nearest_prop(match, actor_transform->x_q16);
    uint32_t flags = 0U;
    uint32_t object_id = 0U;

    if (prop_index < 0) {
        flags = POTREBY_SCENE_MISS;
    } else {
        PotrebySceneProp *prop = &match->props[(uint32_t)prop_index];
        int32_t direction = target_transform->x_q16 >= actor_transform->x_q16 ? 1 : -1;
        prop->available = 0U;
        prop->in_flight = 1U;
        prop->owner = actor_index;
        prop->life_ticks = 0U;
        prop->velocity_x_q16 = direction * (SCENE_ONE * 28) / 100;
        prop->velocity_y_q16 = (SCENE_ONE * 9) / 100;
        object_id = prop->object_id;
    }

    scene_emit(match, report, tick, POTREBY_SCENE_EVENT_PROP_THROW,
        actor_index, actor_index == 1U ? 2U : 1U, object_id,
        actor_transform->x_q16, actor_transform->y_q16, 0U, flags);
}

static void scene_prop_step(
    PotrebyMatch *match, DakGameTransform *p1, DakGameTransform *p2,
    uint64_t tick, PotrebyStepReport *report, PotrebySceneDamage *damage
) {
    uint32_t index;

    for (index = 0U; index < POTREBY_SCENE_PROP_COUNT; ++index) {
        PotrebySceneProp *prop = &match->props[index];
        DakGameTransform *target_transform;
        PotrebyFighterState *target_state;
        uint32_t target_index;

        if (prop->cooldown_ticks > 0U) {
            --prop->cooldown_ticks;
            if (prop->cooldown_ticks == 0U) {
                prop->available = 1U;
                prop->in_flight = 0U;
                prop->x_q16 = prop->spawn_x_q16;
                prop->y_q16 = prop->spawn_y_q16;
                prop->velocity_x_q16 = 0;
                prop->velocity_y_q16 = 0;
            }
        }
        if (prop->in_flight == 0U) continue;

        prop->x_q16 = scene_add_i32(prop->x_q16, prop->velocity_x_q16);
        prop->y_q16 = scene_add_i32(prop->y_q16, prop->velocity_y_q16);
        prop->velocity_y_q16 = scene_add_i32(prop->velocity_y_q16,
            -((int64_t)SCENE_ONE * 2) / 100);
        prop->velocity_x_q16 = (prop->velocity_x_q16 * 98) / 100;
        if (prop->life_ticks < UINT32_MAX) ++prop->life_ticks;

        target_index = prop->owner == 1U ? 2U : 1U;
        target_transform = target_index == 1U ? p1 : p2;
        target_state = target_index == 1U ? &match->player1 : &match->player2;

        if (scene_abs_diff(prop->x_q16, target_transform->x_q16) <=
                (SCENE_ONE * 48) / 100 &&
            scene_abs_diff(prop->y_q16, target_transform->y_q16) <=
                (SCENE_ONE * 9) / 10) {
            uint32_t amount = 18U + (scene_random(match) % 16U);
            uint32_t flags = POTREBY_SCENE_HIT;
            uint32_t blocked = 0U;

            if (target_state->guarding != 0U && target_state->stamina >= 6) {
                amount /= 5U;
                if (amount == 0U) amount = 1U;
                target_state->stamina -= 6;
                blocked = 1U;
                flags |= POTREBY_SCENE_BLOCKED;
            }
            if (target_index == 1U) {
                scene_damage_add(&damage->damage_to_p1, amount);
                damage->blocked_to_p1 = blocked;
            } else {
                scene_damage_add(&damage->damage_to_p2, amount);
                damage->blocked_to_p2 = blocked;
            }
            scene_emit(match, report, tick, POTREBY_SCENE_EVENT_PROP_IMPACT,
                prop->owner, target_index, prop->object_id, prop->x_q16,
                prop->y_q16, amount, flags);
            prop->in_flight = 0U;
            prop->cooldown_ticks = 75U;
        } else if (prop->life_ticks >= 90U ||
                   scene_abs_diff(prop->x_q16, 0) > SCENE_ARENA_LIMIT) {
            prop->in_flight = 0U;
            prop->cooldown_ticks = 45U;
        }
    }
}

static void scene_apply_wall_and_gravity(
    PotrebyMatch *match, DakGameTransform *transform, uint32_t fighter,
    uint64_t tick, PotrebyStepReport *report
) {
    if (transform->x_q16 > SCENE_ARENA_LIMIT) {
        transform->x_q16 = SCENE_ARENA_LIMIT;
        transform->y_q16 = scene_add_i32(transform->y_q16, SCENE_ONE / 4);
        scene_emit(match, report, tick, POTREBY_SCENE_EVENT_WALL_BOUNCE,
            fighter, fighter == 1U ? 2U : 1U, 0U, transform->x_q16,
            transform->y_q16, 0U, 0U);
    } else if (transform->x_q16 < -SCENE_ARENA_LIMIT) {
        transform->x_q16 = -SCENE_ARENA_LIMIT;
        transform->y_q16 = scene_add_i32(transform->y_q16, SCENE_ONE / 4);
        scene_emit(match, report, tick, POTREBY_SCENE_EVENT_WALL_BOUNCE,
            fighter, fighter == 1U ? 2U : 1U, 0U, transform->x_q16,
            transform->y_q16, 0U, 0U);
    }

    if (transform->y_q16 > 0) {
        transform->y_q16 = scene_add_i32(transform->y_q16,
            -((int64_t)SCENE_ONE * 6) / 100);
        if (transform->y_q16 <= 0) {
            transform->y_q16 = 0;
            scene_emit(match, report, tick, POTREBY_SCENE_EVENT_LANDING,
                fighter, fighter == 1U ? 2U : 1U, 0U,
                transform->x_q16, transform->y_q16, 0U, 0U);
        }
    }
}

void potreby_scene_step(
    PotrebyMatch *match, DakGameTransform *p1, DakGameTransform *p2,
    uint64_t tick, PotrebyStepReport *report, PotrebySceneDamage *damage_out
) {
    if (match == NULL || p1 == NULL || p2 == NULL || report == NULL || damage_out == NULL)
        return;
    memset(damage_out, 0, sizeof(*damage_out));

    if (match->chaos_chain_active == 0U) {
        if (match->chaos_cooldown_ticks > 0U) --match->chaos_cooldown_ticks;
        if (match->chaos_cooldown_ticks == 0U) scene_start_chain(match);
    }

    if (match->chaos_chain_active != 0U) {
        if (match->chaos_chain_delay > 0U) {
            --match->chaos_chain_delay;
        } else if (match->chaos_chain_cursor < match->chaos_chain_length) {
            uint32_t actor_index = 1U +
                ((match->chaos_chain_owner - 1U + match->chaos_chain_cursor) & 1U);
            uint32_t action = match->chaos_chain_actions[match->chaos_chain_cursor];
            DakGameTransform *actor = actor_index == 1U ? p1 : p2;
            DakGameTransform *target = actor_index == 1U ? p2 : p1;
            PotrebyFighterState *defender = actor_index == 1U ?
                &match->player2 : &match->player1;
            int32_t direction = target->x_q16 >= actor->x_q16 ? 1 : -1;

            switch (action) {
                case POTREBY_SCENE_DASH:
                    actor->x_q16 = scene_add_i32(actor->x_q16,
                        (int64_t)direction * ((SCENE_ONE * 65) / 100));
                    scene_emit(match, report, tick, POTREBY_SCENE_EVENT_DASH,
                        actor_index, actor_index == 1U ? 2U : 1U, 0U,
                        actor->x_q16, actor->y_q16, 0U, 0U);
                    break;
                case POTREBY_SCENE_VAULT:
                    actor->x_q16 = scene_add_i32(actor->x_q16,
                        (int64_t)direction * (SCENE_ONE / 8));
                    actor->y_q16 = scene_add_i32(actor->y_q16,
                        ((int64_t)SCENE_ONE * 85) / 100);
                    scene_emit(match, report, tick, POTREBY_SCENE_EVENT_VAULT,
                        actor_index, actor_index == 1U ? 2U : 1U, 0U,
                        actor->x_q16, actor->y_q16, 0U, 0U);
                    break;
                case POTREBY_SCENE_SLIDE:
                    actor->x_q16 = scene_add_i32(actor->x_q16,
                        (int64_t)direction * (SCENE_ONE / 2));
                    actor->y_q16 = SCENE_ONE / 20;
                    scene_emit(match, report, tick, POTREBY_SCENE_EVENT_SLIDE,
                        actor_index, actor_index == 1U ? 2U : 1U, 0U,
                        actor->x_q16, actor->y_q16, 0U, 0U);
                    break;
                case POTREBY_SCENE_SIDE_SWITCH:
                    actor->x_q16 = scene_add_i32(target->x_q16,
                        -(int64_t)direction * ((SCENE_ONE * 72) / 100));
                    actor->y_q16 = scene_add_i32(actor->y_q16, SCENE_ONE / 10);
                    scene_emit(match, report, tick, POTREBY_SCENE_EVENT_SIDE_SWITCH,
                        actor_index, actor_index == 1U ? 2U : 1U, 0U,
                        actor->x_q16, actor->y_q16, 0U, 0U);
                    break;
                case POTREBY_SCENE_ZONE_REBOUND:
                    if (scene_abs_diff(actor->x_q16, 0) <= SCENE_CENTER_ZONE) {
                        actor->x_q16 = scene_add_i32(actor->x_q16,
                            (int64_t)direction * ((SCENE_ONE * 35) / 100));
                        actor->y_q16 = scene_add_i32(actor->y_q16,
                            ((int64_t)SCENE_ONE * 45) / 100);
                        scene_emit(match, report, tick, POTREBY_SCENE_EVENT_ZONE_REBOUND,
                            actor_index, actor_index == 1U ? 2U : 1U, 1U,
                            actor->x_q16, actor->y_q16, 0U, 0U);
                    } else {
                        actor->x_q16 = actor->x_q16 > 0 ?
                            SCENE_ARENA_LIMIT - (SCENE_ONE * 6) / 10 :
                            -SCENE_ARENA_LIMIT + (SCENE_ONE * 6) / 10;
                        actor->y_q16 = scene_add_i32(actor->y_q16, SCENE_ONE / 4);
                        scene_emit(match, report, tick, POTREBY_SCENE_EVENT_ZONE_REBOUND,
                            actor_index, actor_index == 1U ? 2U : 1U, 2U,
                            actor->x_q16, actor->y_q16, 0U, 0U);
                    }
                    break;
                case POTREBY_SCENE_THROW_PROP:
                    scene_throw_prop(match, actor_index, actor, target, tick, report);
                    break;
                case POTREBY_SCENE_LUCKY_STRIKE:
                    scene_strike(match, actor_index, action, actor, target,
                        defender, tick, report, damage_out);
                    break;
                case POTREBY_SCENE_CHAIN_STRIKE:
                    /* The linked-strike beat is a readable two-hit burst. */
                    scene_strike(match, actor_index, action, actor, target,
                        defender, tick, report, damage_out);
                    actor->x_q16 = scene_add_i32(actor->x_q16,
                        (int64_t)direction * (SCENE_ONE / 5));
                    scene_strike(match, actor_index, action, actor, target,
                        defender, tick, report, damage_out);
                    break;
                default:
                    break;
            }

            ++match->chaos_chain_cursor;
            if (match->chaos_chain_cursor >= match->chaos_chain_length) {
                match->chaos_chain_active = 0U;
                match->chaos_cooldown_ticks = 8U + (scene_random(match) % 20U);
            } else {
                match->chaos_chain_delay = 3U + (scene_random(match) % 4U);
            }
        }
    }

    scene_apply_wall_and_gravity(match, p1, 1U, tick, report);
    scene_apply_wall_and_gravity(match, p2, 2U, tick, report);
    scene_prop_step(match, p1, p2, tick, report, damage_out);
}
