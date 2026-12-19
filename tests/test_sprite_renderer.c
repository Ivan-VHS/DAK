#include "dak/game/sprite_renderer.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct SpriteFixture {
    DakSpriteRenderer renderer;
    DakSpriteRendererConfig config;
    DakSpriteAtlasPage pages[2];
    DakSpriteFrame frames[4];
    DakSpriteClip clips[3];
    uint32_t order[8];
    uint32_t scratch[8];
    uint32_t atlas_pixels[4];
    uint32_t target_pixels[64];
    DakSpriteTarget target;
} SpriteFixture;

static void fixture_init(SpriteFixture *fixture) {
    memset(fixture, 0, sizeof(*fixture));
    fixture->atlas_pixels[0] = UINT32_C(0xffff0000);
    fixture->atlas_pixels[1] = UINT32_C(0xff00ff00);
    fixture->atlas_pixels[2] = UINT32_C(0x00000000);
    fixture->atlas_pixels[3] = UINT32_C(0xff0000ff);

    fixture->frames[0].page_id = 7U;
    fixture->frames[0].page_generation = 1U;
    fixture->frames[0].x = 0U;
    fixture->frames[0].y = 0U;
    fixture->frames[0].width = 1U;
    fixture->frames[0].height = 1U;
    fixture->frames[0].duration_us = 10U;

    fixture->frames[1].page_id = 7U;
    fixture->frames[1].page_generation = 1U;
    fixture->frames[1].x = 1U;
    fixture->frames[1].y = 0U;
    fixture->frames[1].width = 1U;
    fixture->frames[1].height = 1U;
    fixture->frames[1].duration_us = 10U;

    fixture->frames[2].page_id = 7U;
    fixture->frames[2].page_generation = 1U;
    fixture->frames[2].x = 0U;
    fixture->frames[2].y = 1U;
    fixture->frames[2].width = 1U;
    fixture->frames[2].height = 1U;
    fixture->frames[2].duration_us = 10U;

    fixture->frames[3].page_id = 7U;
    fixture->frames[3].page_generation = 1U;
    fixture->frames[3].x = 1U;
    fixture->frames[3].y = 1U;
    fixture->frames[3].width = 1U;
    fixture->frames[3].height = 1U;
    fixture->frames[3].duration_us = 10U;

    fixture->clips[0].asset_id = 100U;
    fixture->clips[0].first_frame = 0U;
    fixture->clips[0].frame_count = 2U;
    fixture->clips[0].duration_us = 20U;
    fixture->clips[0].playback_mode = DAK_SPRITE_PLAY_LOOP;

    fixture->clips[1].asset_id = 200U;
    fixture->clips[1].first_frame = 2U; /* transparent texel */
    fixture->clips[1].frame_count = 1U;
    fixture->clips[1].duration_us = 10U;
    fixture->clips[1].playback_mode = DAK_SPRITE_PLAY_ONCE;

    fixture->clips[2].asset_id = 300U;
    fixture->clips[2].first_frame = 3U; /* opaque blue texel */
    fixture->clips[2].frame_count = 1U;
    fixture->clips[2].duration_us = 10U;
    fixture->clips[2].playback_mode = DAK_SPRITE_PLAY_ONCE;

    fixture->config.struct_size = (uint32_t)sizeof(fixture->config);
    fixture->config.abi_major = DAK_SPRITE_RENDERER_ABI_MAJOR;
    fixture->config.abi_minor = DAK_SPRITE_RENDERER_ABI_MINOR;
    fixture->config.pages = fixture->pages;
    fixture->config.page_capacity = 2U;
    fixture->config.frames = fixture->frames;
    fixture->config.frame_count = 4U;
    fixture->config.clips = fixture->clips;
    fixture->config.clip_count = 3U;
    fixture->config.sort_order = fixture->order;
    fixture->config.sort_scratch = fixture->scratch;
    fixture->config.sort_capacity = 8U;
    assert(dak_sprite_renderer_init(&fixture->renderer, &fixture->config) ==
           DAK_SPRITE_OK);

    {
        DakSpriteAtlasPage page;
        memset(&page, 0, sizeof(page));
        page.page_id = 7U;
        page.generation = 1U;
        page.width = 2U;
        page.height = 2U;
        page.pitch_bytes = 8U;
        page.buffer_bytes = sizeof(fixture->atlas_pixels);
        page.pixels = fixture->atlas_pixels;
        assert(dak_sprite_atlas_page_register(&fixture->renderer, &page) ==
               DAK_SPRITE_OK);
    }

    fixture->target.pixels = fixture->target_pixels;
    fixture->target.buffer_bytes = sizeof(fixture->target_pixels);
    fixture->target.width = 8U;
    fixture->target.height = 8U;
    fixture->target.pitch_bytes = 8U * 4U;
}

static DakSpriteInstance make_instance(uint64_t asset_id, int32_t x, int32_t y,
                                       int32_t layer) {
    DakSpriteInstance instance;
    memset(&instance, 0, sizeof(instance));
    instance.asset_id = asset_id;
    instance.x_q16 = x * DAK_SPRITE_RENDERER_Q16_ONE;
    instance.y_q16 = y * DAK_SPRITE_RENDERER_Q16_ONE;
    instance.scale_x_q16 = DAK_SPRITE_RENDERER_Q16_ONE;
    instance.scale_y_q16 = DAK_SPRITE_RENDERER_Q16_ONE;
    instance.layer = layer;
    instance.tint_argb = UINT32_C(0xffffffff);
    return instance;
}

static void test_live_animation_resolves_frames_from_clock(void) {
    SpriteFixture fixture;
    DakSpriteRenderStats stats;
    DakSpriteInstance instance = make_instance(100U, 2, 3, 0);
    fixture_init(&fixture);

    assert(dak_sprite_renderer_render(&fixture.renderer, &fixture.target,
        &instance, 1U, 0U, &stats) == DAK_SPRITE_OK);
    assert(fixture.target_pixels[3U * 8U + 2U] == UINT32_C(0xffff0000));
    assert(stats.drawn_instances == 1U);

    memset(fixture.target_pixels, 0, sizeof(fixture.target_pixels));
    assert(dak_sprite_renderer_render(&fixture.renderer, &fixture.target,
        &instance, 1U, 10U, &stats) == DAK_SPRITE_OK);
    assert(fixture.target_pixels[3U * 8U + 2U] == UINT32_C(0xff00ff00));

    memset(fixture.target_pixels, 0, sizeof(fixture.target_pixels));
    assert(dak_sprite_renderer_render(&fixture.renderer, &fixture.target,
        &instance, 1U, 20U, &stats) == DAK_SPRITE_OK);
    assert(fixture.target_pixels[3U * 8U + 2U] == UINT32_C(0xffff0000));
}

static void test_transparent_texels_do_not_modify_neighbour_pixels(void) {
    SpriteFixture fixture;
    DakSpriteRenderStats stats;
    DakSpriteInstance instance = make_instance(200U, 1, 1, 0);
    fixture_init(&fixture);
    fixture.target_pixels[1U * 8U + 2U] = UINT32_C(0xff112233);

    /* Asset 200 samples a fully transparent atlas texel. */
    assert(dak_sprite_renderer_render(&fixture.renderer, &fixture.target,
        &instance, 1U, 100U, &stats) == DAK_SPRITE_OK);
    assert(fixture.target_pixels[1U * 8U + 1U] == UINT32_C(0x00000000));
    assert(fixture.target_pixels[1U * 8U + 2U] == UINT32_C(0xff112233));
    assert(stats.covered_pixels == 0U);
}

static void test_painter_order_is_stable_by_layer_and_y(void) {
    SpriteFixture fixture;
    DakSpriteRenderStats stats;
    DakSpriteInstance instances[2];
    fixture_init(&fixture);
    instances[0] = make_instance(300U, 2, 2, 0); /* blue */
    instances[1] = make_instance(100U, 2, 2, 1); /* red at time zero */
    instances[0].layer = 0;
    instances[1].layer = 1;

    assert(dak_sprite_renderer_render(&fixture.renderer, &fixture.target,
        instances, 2U, 0U, &stats) == DAK_SPRITE_OK);
    assert(fixture.target_pixels[2U * 8U + 2U] == UINT32_C(0xffff0000));
    assert(stats.drawn_instances == 2U);
    assert(stats.atlas_page_switches == 1U);
}

static void test_streamed_page_unload_and_generation_guard(void) {
    SpriteFixture fixture;
    DakSpriteRenderStats stats;
    DakSpriteInstance instance = make_instance(100U, 0, 0, 0);
    fixture_init(&fixture);
    assert(dak_sprite_atlas_page_unload(&fixture.renderer, 7U, 99U) ==
           DAK_SPRITE_STALE_PAGE);
    assert(dak_sprite_atlas_page_unload(&fixture.renderer, 7U, 1U) ==
           DAK_SPRITE_OK);
    assert(dak_sprite_renderer_render(&fixture.renderer, &fixture.target,
        &instance, 1U, 0U, &stats) == DAK_SPRITE_OK);
    assert(stats.drawn_instances == 0U);
    assert(stats.skipped_instances == 1U);
}

static void test_bad_input_fails_before_mutating_target(void) {
    SpriteFixture fixture;
    DakSpriteRenderStats stats;
    DakSpriteInstance instance = make_instance(100U, 0, 0, 0);
    fixture_init(&fixture);
    fixture.target_pixels[0] = UINT32_C(0xffabcdef);
    instance.scale_x_q16 = 0;
    assert(dak_sprite_renderer_render(&fixture.renderer, &fixture.target,
        &instance, 1U, 0U, &stats) == DAK_SPRITE_INVALID_ARGUMENT);
    assert(fixture.target_pixels[0] == UINT32_C(0xffabcdef));
}

static void test_page_generation_must_match_frame_metadata(void) {
    SpriteFixture fixture;
    DakSpriteRenderStats stats;
    DakSpriteInstance instance = make_instance(100U, 0, 0, 0);
    DakSpriteAtlasPage replacement;
    fixture_init(&fixture);
    assert(dak_sprite_atlas_page_unload(&fixture.renderer, 7U, 1U) ==
           DAK_SPRITE_OK);
    memset(&replacement, 0, sizeof(replacement));
    replacement.page_id = 7U;
    replacement.generation = 2U;
    replacement.width = 2U;
    replacement.height = 2U;
    replacement.pitch_bytes = 8U;
    replacement.buffer_bytes = sizeof(fixture.atlas_pixels);
    replacement.pixels = fixture.atlas_pixels;
    assert(dak_sprite_atlas_page_register(&fixture.renderer, &replacement) ==
           DAK_SPRITE_OK);
    assert(dak_sprite_renderer_render(&fixture.renderer, &fixture.target,
        &instance, 1U, 0U, &stats) == DAK_SPRITE_OK);
    assert(stats.drawn_instances == 0U);
    assert(stats.skipped_instances == 1U);
}

int main(void) {
    test_live_animation_resolves_frames_from_clock();
    test_transparent_texels_do_not_modify_neighbour_pixels();
    test_painter_order_is_stable_by_layer_and_y();
    test_streamed_page_unload_and_generation_guard();
    test_bad_input_fails_before_mutating_target();
    test_page_generation_must_match_frame_metadata();
    puts("DAK_SPRITE_RENDERER_V1:PASS");
    return 0;
}
