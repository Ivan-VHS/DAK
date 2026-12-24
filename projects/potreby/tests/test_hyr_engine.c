#include "potreby/hyr_engine.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void make_match(PotrebyMatch *match) {
    assert(potreby_match_init_seeded(
        match, "kurt", "vita", 960U, 99U, UINT64_C(0x485952454E47494E)) == POTREBY_OK);
}

static int contains_pixel(const uint32_t *pixels, size_t count, uint32_t value) {
    size_t index;
    for (index = 0U; index < count; ++index) {
        if (pixels[index] == value) return 1;
    }
    return 0;
}

static void test_engine_clock_sync_hash_and_broadphase(void) {
    PotrebyMatch match;
    PotrebyHyrEngine engine;
    PotrebyHyrEngineReport report;
    HyrPair pairs[HYR_MAX_PAIRS];
    size_t required = 0U;
    const HyrWorld *world;

    make_match(&match);
    assert(potreby_hyr_engine_init(&engine, UINT64_C(0x504F5452454259)) ==
           POTREBY_HYR_ENGINE_OK);
    assert(potreby_hyr_engine_advance_clock(
        &engine, UINT64_C(16666667), 4U, &report) == POTREBY_HYR_ENGINE_OK);
    assert(report.clock.steps == 1U);
    assert(report.clock.tick == 1U);
    assert(potreby_match_step(&match) == POTREBY_OK);

    match.fighters[0].x_px = 300;
    match.fighters[0].previous_x_px = 300;
    match.fighters[1].x_px = 320;
    match.fighters[1].previous_x_px = 320;
    assert(potreby_hyr_engine_sync_match(&engine, &match, &report) ==
           POTREBY_HYR_ENGINE_OK);
    assert(report.synced_match_step == match.step_index);
    assert(report.world_state_hash != 0U);
    assert(report.collision_pair_count == 1U);

    assert(potreby_hyr_engine_collision_pairs(
        &engine, pairs, HYR_MAX_PAIRS, &required) == POTREBY_HYR_ENGINE_OK);
    assert(required == 1U);
    assert(pairs[0].a == 0U && pairs[0].b == 1U);

    world = potreby_hyr_engine_world(&engine);
    assert(world != NULL);
    assert(world->tick == 1U);
    assert(world->entities[engine.fighter_entities[0].index].active == 1U);
    assert(world->entities[engine.fighter_entities[1].index].active == 1U);
}

static void test_clock_budget_and_stale_snapshot_guard(void) {
    PotrebyMatch match;
    PotrebyHyrEngine engine;
    PotrebyHyrEngineReport report;
    PotrebyMatch older;

    make_match(&match);
    assert(potreby_hyr_engine_init(&engine, UINT64_C(0x504F545245425A)) ==
           POTREBY_HYR_ENGINE_OK);
    assert(potreby_hyr_engine_advance_clock(
        &engine, UINT64_C(100000000), 4U, &report) == POTREBY_HYR_ENGINE_OK);
    assert(report.clock.steps == 4U);
    assert(report.clock.tick == 4U);
    for (uint32_t tick = 0U; tick < report.clock.steps; ++tick) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }

    assert(potreby_hyr_engine_sync_match(&engine, &match, &report) ==
           POTREBY_HYR_ENGINE_OK);
    older = match;
    for (uint32_t tick = 0U; tick < 3U; ++tick) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(potreby_hyr_engine_sync_match(&engine, &match, &report) ==
           POTREBY_HYR_ENGINE_OK);
    older.step_index += 1U;
    assert(potreby_hyr_engine_sync_match(&engine, &older, NULL) ==
           POTREBY_HYR_ENGINE_STALE_MATCH);

    assert(potreby_hyr_engine_advance_clock(
        &engine, UINT64_C(500000000), 4U, &report) ==
        POTREBY_HYR_ENGINE_RUNTIME_ERROR);
}

static void test_software_fallback_renderer(void) {
    PotrebyMatch match;
    PotrebyHyrEngine engine;
    uint32_t pixels[640U * 200U];
    HyrSurface surface = {pixels, sizeof(pixels), 640U, 200U, 640U};
    HyrCamera camera = {
        150 * HYR_Q16_ONE,
        -32 * HYR_Q16_ONE,
        HYR_Q16_ONE
    };

    make_match(&match);
    match.fighters[0].x_px = 300;
    match.fighters[1].x_px = 320;
    assert(potreby_hyr_engine_init(&engine, UINT64_C(0x504F5452454251)) ==
           POTREBY_HYR_ENGINE_OK);
    assert(potreby_hyr_engine_sync_match(&engine, &match, NULL) ==
           POTREBY_HYR_ENGINE_OK);
    assert(potreby_hyr_engine_render_software(
        &engine, surface, camera, UINT32_C(0xFF101010)) ==
        POTREBY_HYR_ENGINE_OK);
    /* Collision proxies must never be shown as solid-colour fighter boxes. */
    assert(!contains_pixel(pixels, 640U * 200U, match.fighters[0].definition->accent_argb));
    assert(!contains_pixel(pixels, 640U * 200U, match.fighters[1].definition->accent_argb));
    assert(contains_pixel(pixels, 640U * 200U, UINT32_C(0xFF101010)));
}

static void test_animation_track_and_atlas_renderer(void) {
    PotrebyMatch match;
    uint32_t atlas_pixels[4] = {
        UINT32_C(0xFFFFFFFF), UINT32_C(0xFFFF0000),
        UINT32_C(0xFF00FF00), UINT32_C(0xFF0000FF)
    };
    uint32_t output[64U * 64U];
    HyrPresentationFrame frames[2] = {
        {0U, 0U, 2U, 2U, 1, 1, 1U, 0U, 0U},
        {2U, 0U, 2U, 2U, 1, 1, 1U, 0U, UINT32_C(0x02)}
    };
    HyrPresentationClip clip = {frames, 2U, 1U, 0U};
    HyrPresentationAtlas atlas = {
        atlas_pixels, sizeof(atlas_pixels), 4U, 1U, 4U
    };
    HyrPresentationSurface surface = {
        output, sizeof(output), 64U, 64U, 64U
    };
    HyrPresentationCamera camera = {
        28 * HYR_PRESENTATION_Q16_ONE,
        0,
        HYR_PRESENTATION_Q16_ONE
    };
    PotrebyHyrAnimationTrack tracks[POTREBY_HYR_ENGINE_FIGHTERS];
    HyrPresentationEvent events[2];
    size_t required_events = 0U;

    make_match(&match);
    match.fighters[0].x_px = 16;
    match.fighters[1].x_px = 40;
    assert(potreby_hyr_animation_track_init(&tracks[0], atlas, &clip) ==
           POTREBY_HYR_ENGINE_PRESENTATION_ERROR);
    /* The atlas must contain both authored frame rectangles. */
    frames[0] = (HyrPresentationFrame){0U, 0U, 2U, 1U, 1, 0, 1U, 0U, 0U};
    frames[1] = (HyrPresentationFrame){2U, 0U, 2U, 1U, 1, 0, 1U, 0U, UINT32_C(0x02)};
    clip = (HyrPresentationClip){frames, 2U, 1U, 0U};
    assert(potreby_hyr_animation_track_init(&tracks[0], atlas, &clip) ==
           POTREBY_HYR_ENGINE_OK);
    assert(potreby_hyr_animation_track_init(&tracks[1], atlas, &clip) ==
           POTREBY_HYR_ENGINE_OK);

    assert(potreby_hyr_animation_track_advance(
        &tracks[0], 1U, NULL, 0U, &required_events) ==
        POTREBY_HYR_ENGINE_BUFFER_TOO_SMALL);
    assert(required_events == 1U);
    assert(tracks[0].player.frame_index == 0U);

    assert(potreby_hyr_animation_track_advance(
        &tracks[0], 1U, events, 2U, &required_events) == POTREBY_HYR_ENGINE_OK);
    assert(required_events == 1U);
    assert(events[0].frame_index == 1U);
    assert(events[0].event_flags == UINT32_C(0x02));

    assert(potreby_hyr_engine_render_atlas(
        &match, tracks, surface, camera, UINT32_C(0xFF202020)) ==
        POTREBY_HYR_ENGINE_OK);
    assert(contains_pixel(output, 64U * 64U, UINT32_C(0xFF0000FF)));
}

int main(void) {
    test_engine_clock_sync_hash_and_broadphase();
    test_clock_budget_and_stale_snapshot_guard();
    test_software_fallback_renderer();
    test_animation_track_and_atlas_renderer();
    puts("Potreby HopeYouRise engine integration tests passed.");
    return 0;
}
