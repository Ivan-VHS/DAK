#include "potreby/hyr_engine.h"

#include <limits.h>
#include <string.h>

static PotrebyHyrEngineStatus map_hyr_status(HyrStatus status) {
    if (status == HYR_OK) return POTREBY_HYR_ENGINE_OK;
    if (status == HYR_BUFFER_SMALL) return POTREBY_HYR_ENGINE_BUFFER_TOO_SMALL;
    if (status == HYR_INVALID || status == HYR_CAPACITY || status == HYR_STALE ||
        status == HYR_OVERFLOW) return POTREBY_HYR_ENGINE_RUNTIME_ERROR;
    return POTREBY_HYR_ENGINE_RUNTIME_ERROR;
}

static int match_view_valid(const PotrebyMatch *match) {
    uint32_t index;
    if (match == NULL || match->magic != POTREBY_MATCH_MAGIC ||
        match->arena_width_px < POTREBY_MIN_ARENA_WIDTH_PX ||
        match->arena_width_px > POTREBY_MAX_ARENA_WIDTH_PX) return 0;
    for (index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyFighter *fighter = &match->fighters[index];
        const PotrebyFighterDefinition *definition = fighter->definition;
        if (definition == NULL || definition->max_health == 0U ||
            fighter->health > definition->max_health ||
            fighter->x_px < 0 || fighter->x_px > (int32_t)match->arena_width_px ||
            (fighter->facing != 1 && fighter->facing != -1) ||
            definition->pushbox.width <= 0 || definition->pushbox.height <= 0 ||
            definition->hurtbox.width <= 0 || definition->hurtbox.height <= 0) return 0;
    }
    return 1;
}

static int pixel_to_world_q16(int32_t pixels, int32_t *out) {
    int64_t scaled;
    if (out == NULL) return 0;
    scaled = (int64_t)pixels * (int64_t)HYR_Q16_ONE;
    if (scaled < INT32_MIN || scaled > INT32_MAX) return 0;
    *out = (int32_t)scaled;
    return 1;
}

static PotrebyHyrEngineStatus report_fill(
    const PotrebyHyrEngine *engine,
    const HyrReport *clock,
    PotrebyHyrEngineReport *out) {
    HyrStatus status;
    uint64_t hash = 0U;
    HyrReport empty_clock = {
        0U, engine->world.tick,
        engine->world.accumulator / UINT64_C(1000000000)
    };
    if (out == NULL) return POTREBY_HYR_ENGINE_OK;
    status = hyr_world_state_hash(&engine->world, &hash);
    if (status != HYR_OK) return map_hyr_status(status);
    out->clock = clock != NULL ? *clock : empty_clock;
    out->world_state_hash = hash;
    out->synced_match_step = engine->last_match_step;
    out->collision_pair_count = engine->collision_pair_count;
    return POTREBY_HYR_ENGINE_OK;
}

PotrebyHyrEngineStatus potreby_hyr_engine_init(
    PotrebyHyrEngine *engine,
    uint64_t world_id) {
    uint32_t index;
    HyrStatus status;
    if (engine == NULL || world_id == 0U) return POTREBY_HYR_ENGINE_INVALID_ARGUMENT;
    memset(engine, 0, sizeof(*engine));
    status = hyr_world_init(&engine->world, world_id, POTREBY_HYR_ENGINE_TICK_HZ);
    if (status != HYR_OK) return map_hyr_status(status);
    for (index = 0U; index < POTREBY_HYR_ENGINE_FIGHTERS; ++index) {
        status = hyr_entity_create(&engine->world, &engine->fighter_entities[index]);
        if (status != HYR_OK) {
            memset(engine, 0, sizeof(*engine));
            return map_hyr_status(status);
        }
    }
    engine->initialized = 1U;
    return POTREBY_HYR_ENGINE_OK;
}

PotrebyHyrEngineStatus potreby_hyr_engine_advance_clock(
    PotrebyHyrEngine *engine,
    uint64_t elapsed_ns,
    uint32_t max_steps,
    PotrebyHyrEngineReport *report_out) {
    HyrReport report;
    HyrStatus status;
    PotrebyHyrEngineStatus report_status;
    if (engine == NULL || engine->initialized != 1U) {
        return POTREBY_HYR_ENGINE_NOT_INITIALIZED;
    }
    status = hyr_advance(&engine->world, elapsed_ns, max_steps, &report);
    if (status != HYR_OK) return map_hyr_status(status);
    report_status = report_fill(engine, &report, report_out);
    return report_status;
}

PotrebyHyrEngineStatus potreby_hyr_engine_sync_match(
    PotrebyHyrEngine *engine,
    const PotrebyMatch *match,
    PotrebyHyrEngineReport *report_out) {
    HyrPair pairs[1];
    size_t required_pairs = 0U;
    uint32_t index;
    HyrStatus status;

    if (engine == NULL || engine->initialized != 1U) {
        return POTREBY_HYR_ENGINE_NOT_INITIALIZED;
    }
    if (!match_view_valid(match)) return POTREBY_HYR_ENGINE_INVALID_ARGUMENT;
    if (engine->has_synced_match != 0U && match->step_index < engine->last_match_step) {
        return POTREBY_HYR_ENGINE_STALE_MATCH;
    }

    /* Validate and write the two render proxies from one authoritative snapshot. */
    for (index = 0U; index < POTREBY_HYR_ENGINE_FIGHTERS; ++index) {
        const PotrebyFighter *fighter = &match->fighters[index];
        const PotrebyFighterDefinition *definition = fighter->definition;
        const PotrebyRect pushbox = definition->pushbox;
        int32_t center_x_px = fighter->x_px + (int32_t)pushbox.x + (int32_t)pushbox.width / 2;
        int32_t center_y_px = (int32_t)pushbox.y + (int32_t)pushbox.height / 2;
        int32_t center_x_q16;
        int32_t center_y_q16;
        HyrTransform transform;
        HyrBody body;
        HyrSprite sprite;

        if (!pixel_to_world_q16(center_x_px, &center_x_q16) ||
            !pixel_to_world_q16(center_y_px, &center_y_q16)) {
            return POTREBY_HYR_ENGINE_INVALID_ARGUMENT;
        }

        transform = (HyrTransform){
            center_x_q16, center_y_q16, HYR_Q16_ONE, HYR_Q16_ONE
        };
        body = (HyrBody){
            ((int32_t)pushbox.width * HYR_Q16_ONE) / 2,
            ((int32_t)pushbox.height * HYR_Q16_ONE) / 2,
            UINT32_C(1), UINT32_C(1)
        };
        /* AXIS-7 and LOOM-3 are rendered from their authored vector art by
         * the native host. Keep their HYR collision proxies, but do not draw
         * the old solid-colour placeholder rectangle underneath the artwork. */
        const uint32_t render_color =
            (strcmp(definition->id, "ivan") == 0 ||
             strcmp(definition->id, "mora") == 0)
                ? UINT32_C(0x00000000)
                : definition->accent_argb;
        sprite = (HyrSprite){
            render_color,
            (int32_t)pushbox.width,
            (int32_t)pushbox.height,
            100 + (int32_t)index
        };

        status = hyr_transform_set(&engine->world, engine->fighter_entities[index], transform);
        if (status != HYR_OK) return map_hyr_status(status);
        status = hyr_body_set(&engine->world, engine->fighter_entities[index], body);
        if (status != HYR_OK) return map_hyr_status(status);
        status = hyr_sprite_set(&engine->world, engine->fighter_entities[index], sprite);
        if (status != HYR_OK) return map_hyr_status(status);
    }

    status = hyr_collide_aabb(&engine->world, pairs, 1U, &required_pairs);
    if (status != HYR_OK) return map_hyr_status(status);
    engine->collision_pair_count = required_pairs;
    engine->last_match_step = match->step_index;
    engine->has_synced_match = 1U;
    return report_fill(engine, NULL, report_out);
}

PotrebyHyrEngineStatus potreby_hyr_engine_collision_pairs(
    const PotrebyHyrEngine *engine,
    HyrPair *pairs,
    size_t pair_capacity,
    size_t *required_pairs_out) {
    HyrStatus status;
    if (engine == NULL || engine->initialized != 1U) {
        return POTREBY_HYR_ENGINE_NOT_INITIALIZED;
    }
    status = hyr_collide_aabb(&engine->world, pairs, pair_capacity, required_pairs_out);
    return map_hyr_status(status);
}

PotrebyHyrEngineStatus potreby_hyr_engine_render_software(
    const PotrebyHyrEngine *engine,
    HyrSurface target,
    HyrCamera camera,
    uint32_t clear_argb) {
    HyrStatus status;
    if (engine == NULL || engine->initialized != 1U) {
        return POTREBY_HYR_ENGINE_NOT_INITIALIZED;
    }
    status = hyr_render(&engine->world, target, camera, clear_argb);
    return map_hyr_status(status);
}

PotrebyHyrEngineStatus potreby_hyr_animation_track_init(
    PotrebyHyrAnimationTrack *track,
    HyrPresentationAtlas atlas,
    const HyrPresentationClip *clip) {
    HyrPresentationResult status;
    if (track == NULL) return POTREBY_HYR_ENGINE_INVALID_ARGUMENT;
    memset(track, 0, sizeof(*track));
    status = hyr_presentation_clip_validate(&atlas, clip);
    if (status != HYR_PRESENTATION_OK) return POTREBY_HYR_ENGINE_PRESENTATION_ERROR;
    status = hyr_presentation_animation_start(clip, &track->player);
    if (status != HYR_PRESENTATION_OK) return POTREBY_HYR_ENGINE_PRESENTATION_ERROR;
    track->atlas = atlas;
    track->clip = clip;
    track->scale_x_q16 = HYR_PRESENTATION_Q16_ONE;
    track->scale_y_q16 = HYR_PRESENTATION_Q16_ONE;
    track->tint_argb = UINT32_C(0xFFFFFFFF);
    track->initialized = 1U;
    return POTREBY_HYR_ENGINE_OK;
}

PotrebyHyrEngineStatus potreby_hyr_animation_track_restart(
    PotrebyHyrAnimationTrack *track) {
    HyrPresentationResult status;
    if (track == NULL || track->initialized != 1U || track->clip == NULL) {
        return POTREBY_HYR_ENGINE_INVALID_ARGUMENT;
    }
    status = hyr_presentation_animation_start(track->clip, &track->player);
    return status == HYR_PRESENTATION_OK
        ? POTREBY_HYR_ENGINE_OK : POTREBY_HYR_ENGINE_PRESENTATION_ERROR;
}

PotrebyHyrEngineStatus potreby_hyr_animation_track_advance(
    PotrebyHyrAnimationTrack *track,
    uint32_t simulation_ticks,
    HyrPresentationEvent *events,
    size_t event_capacity,
    size_t *required_events_out) {
    HyrPresentationResult status;
    if (track == NULL || track->initialized != 1U || track->clip == NULL) {
        return POTREBY_HYR_ENGINE_INVALID_ARGUMENT;
    }
    status = hyr_presentation_animation_advance(
        track->clip, &track->player, simulation_ticks,
        events, event_capacity, required_events_out);
    if (status == HYR_PRESENTATION_BUFFER_TOO_SMALL) {
        return POTREBY_HYR_ENGINE_BUFFER_TOO_SMALL;
    }
    return status == HYR_PRESENTATION_OK
        ? POTREBY_HYR_ENGINE_OK : POTREBY_HYR_ENGINE_PRESENTATION_ERROR;
}

PotrebyHyrEngineStatus potreby_hyr_engine_render_atlas(
    const PotrebyMatch *match,
    const PotrebyHyrAnimationTrack tracks[POTREBY_HYR_ENGINE_FIGHTERS],
    HyrPresentationSurface target,
    HyrPresentationCamera camera,
    uint32_t clear_argb) {
    HyrPresentationFighter fighters[POTREBY_HYR_ENGINE_FIGHTERS];
    uint32_t index;
    HyrPresentationResult status;

    if (!match_view_valid(match) || tracks == NULL) {
        return POTREBY_HYR_ENGINE_INVALID_ARGUMENT;
    }
    memset(fighters, 0, sizeof(fighters));
    for (index = 0U; index < POTREBY_HYR_ENGINE_FIGHTERS; ++index) {
        const PotrebyFighter *fighter = &match->fighters[index];
        int32_t x_q16;
        if (tracks[index].initialized != 1U || tracks[index].clip == NULL ||
            !pixel_to_world_q16(fighter->x_px, &x_q16)) {
            return POTREBY_HYR_ENGINE_INVALID_ARGUMENT;
        }

        fighters[index].fighter.handle.slot = index;
        fighters[index].fighter.handle.generation = 1U;
        fighters[index].fighter.handle.reserved = 0U;
        fighters[index].fighter.position.x = x_q16;
        fighters[index].fighter.position.y = 0;
        fighters[index].fighter.facing = fighter->facing > 0
            ? HYR_FACING_E : HYR_FACING_W;
        fighters[index].fighter.is_active = 1U;
        fighters[index].atlas = tracks[index].atlas;
        fighters[index].clip = tracks[index].clip;
        fighters[index].player = &tracks[index].player;
        fighters[index].scale_x_q16 = tracks[index].scale_x_q16;
        fighters[index].scale_y_q16 = tracks[index].scale_y_q16;
        fighters[index].layer = tracks[index].layer;
        fighters[index].flip_x = tracks[index].flip_x;
        fighters[index].flip_y = tracks[index].flip_y;
        fighters[index].tint_argb = tracks[index].tint_argb;
    }

    status = hyr_presentation_render(
        fighters, POTREBY_HYR_ENGINE_FIGHTERS, target, camera, clear_argb);
    return status == HYR_PRESENTATION_OK
        ? POTREBY_HYR_ENGINE_OK : POTREBY_HYR_ENGINE_PRESENTATION_ERROR;
}

const HyrWorld *potreby_hyr_engine_world(const PotrebyHyrEngine *engine) {
    return engine != NULL && engine->initialized == 1U ? &engine->world : NULL;
}

const char *potreby_hyr_engine_status_name(PotrebyHyrEngineStatus status) {
    switch (status) {
        case POTREBY_HYR_ENGINE_OK: return "ok";
        case POTREBY_HYR_ENGINE_INVALID_ARGUMENT: return "invalid argument";
        case POTREBY_HYR_ENGINE_NOT_INITIALIZED: return "not initialized";
        case POTREBY_HYR_ENGINE_STALE_MATCH: return "stale match step";
        case POTREBY_HYR_ENGINE_RUNTIME_ERROR: return "HopeYouRise runtime error";
        case POTREBY_HYR_ENGINE_PRESENTATION_ERROR: return "HopeYouRise presentation error";
        case POTREBY_HYR_ENGINE_BUFFER_TOO_SMALL: return "buffer too small";
        default: return "unknown HopeYouRise engine status";
    }
}
