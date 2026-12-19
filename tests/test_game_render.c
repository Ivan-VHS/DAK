#include "dak/game/render.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define Q16 INT32_C(65536)

static DakGameRenderPage page_make(uint32_t id, uint32_t layer, uint16_t alpha, uint32_t resident) {
    DakGameRenderPage p;
    memset(&p, 0, sizeof(p));
    p.page_id = id; p.texture_set_id = 7U; p.texture_layer = layer;
    p.width = 256U; p.height = 256U; p.mip_levels = 1U;
    p.alpha_mode = alpha; p.resident = resident;
    return p;
}

static DakGameRenderFrame frame_make(uint64_t id, uint32_t page, uint32_t x, uint32_t flags) {
    DakGameRenderFrame f;
    memset(&f, 0, sizeof(f));
    f.asset_id = id; f.page_id = page; f.x = x; f.y = 8U;
    f.width = 16U; f.height = 16U; f.flags = flags;
    f.extrusion_pixels = 2U; f.pivot_x_q16 = 8 * Q16; f.pivot_y_q16 = 16 * Q16;
    return f;
}

static DakGameRenderSprite sprite_make(uint64_t id, uint16_t blend, int32_t depth, uint64_t order) {
    DakGameRenderSprite s;
    memset(&s, 0, sizeof(s));
    s.asset_id = id; s.scale_x_q16 = Q16; s.scale_y_q16 = Q16;
    s.local_scale_x_q16 = Q16; s.local_scale_y_q16 = Q16;
    s.tint_argb = UINT32_C(0xffffffff); s.blend_mode = blend;
    s.sampler = DAK_RENDER_LINEAR; s.depth_q16 = depth; s.stable_order = order;
    return s;
}

static DakGameRenderConfig config_make(void) {
    DakGameRenderConfig c;
    memset(&c, 0, sizeof(c));
    c.struct_size = (uint32_t)sizeof(c);
    c.abi_major = DAK_GAME_RENDER_ABI_MAJOR;
    c.abi_minor = DAK_GAME_RENDER_ABI_MINOR;
    return c;
}

static void test_catalog_validation_checks_static_tables(void) {
    DakGameRenderPage pages[2] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_OPAQUE, 1U),
        page_make(2U, 0U, DAK_RENDER_ALPHA_OPAQUE, 1U)
    };
    DakGameRenderFrame frames[3] = {
        frame_make(10U, 1U, 0U, 0U),
        frame_make(20U, 2U, 24U, 0U),
        frame_make(99U, 1U, 48U, 0U)
    };
    DakGameRenderCatalog catalog = {frames, 3U, pages, 2U, 99U};

    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_INVALID_ARGUMENT);
    pages[1].texture_layer = 1U;
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_OK);
    pages[1].pixel_format = DAK_RENDER_PIXEL_INDEX8;
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_INVALID_ARGUMENT);
    pages[1].pixel_format = DAK_RENDER_PIXEL_RGBA8;

    pages[0].resident = 0U;
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_NOT_FOUND);
    pages[0].resident = 1U;

    frames[1].asset_id = 5U;
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_INVALID_ARGUMENT);
    frames[1].asset_id = 20U;

    frames[0].x = 250U;
    assert(dak_game_render_catalog_validate(&catalog) == DAK_GAME_INVALID_ARGUMENT);
}

static DakGameAnimationFrame timeline_frame(uint64_t asset_id, uint32_t duration,
    uint16_t phase) {
    DakGameAnimationFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.asset_id = asset_id;
    frame.duration_ticks = duration;
    frame.phase = phase;
    frame.support_x_q16 = 4 * Q16;
    frame.support_y_q16 = 12 * Q16;
    return frame;
}

static void test_time_based_animation_timeline_build_resolve_and_expand(void) {
    DakGameAnimationPart part;
    DakGameAnimationFrame loop_frames[3];
    DakGameAnimationFrame ping_frames[3];
    DakGameAnimationFrame once_frames[2];
    DakGameAnimationClip clips[3];
    DakGameRenderTimelineClip timeline_clips[3];
    DakGameRenderTimelineFrame timeline_frames[8];
    DakGameAnimationPart timeline_parts[1];
    DakGameRenderTimelineEntry timeline_entries[9];
    DakGameRenderTimelineBuildReport build_report;
    DakGameRenderTimelineCatalog catalog;
    DakGameRenderTimelineTrack track;
    DakGameRenderTimelineResolved resolved;
    DakGameRenderSprite actor;
    DakGameRenderSprite draw_records[2];
    size_t required = 0U;

    memset(&part, 0, sizeof(part));
    part.asset_id = 201U;
    part.palette_id = 7U;
    part.offset_x_q16 = Q16;
    part.scale_x_q16 = Q16;
    part.scale_y_q16 = Q16;
    part.blend_mode = DAK_GAME_ANIMATION_BLEND_NORMAL;
    part.layer = 2;

    loop_frames[0] = timeline_frame(10U, 2U, DAK_GAME_ANIMATION_PHASE_NEUTRAL);
    loop_frames[1] = timeline_frame(20U, 3U, DAK_GAME_ANIMATION_PHASE_ACTIVE);
    loop_frames[1].parts = &part;
    loop_frames[1].part_count = 1U;
    loop_frames[1].palette_id = 5U;
    loop_frames[1].draw_offset_x_q16 = 3 * Q16;
    loop_frames[2] = timeline_frame(30U, 4U, DAK_GAME_ANIMATION_PHASE_RECOVERY);

    ping_frames[0] = timeline_frame(40U, 1U, DAK_GAME_ANIMATION_PHASE_NEUTRAL);
    ping_frames[1] = timeline_frame(50U, 2U, DAK_GAME_ANIMATION_PHASE_ACTIVE);
    ping_frames[2] = timeline_frame(60U, 1U, DAK_GAME_ANIMATION_PHASE_RECOVERY);

    once_frames[0] = timeline_frame(70U, 1U, DAK_GAME_ANIMATION_PHASE_STARTUP);
    once_frames[1] = timeline_frame(80U, 2U, DAK_GAME_ANIMATION_PHASE_ACTIVE);

    memset(clips, 0, sizeof(clips));
    for (size_t i = 0U; i < 3U; ++i) {
        clips[i].struct_size = (uint32_t)sizeof(clips[i]);
        clips[i].abi_major = DAK_GAME_ANIMATION_ABI_MAJOR;
        clips[i].abi_minor = DAK_GAME_ANIMATION_ABI_MINOR;
    }
    clips[0].clip_id = 100U;
    clips[0].total_duration_ticks = 9U;
    clips[0].loop_mode = DAK_GAME_ANIMATION_LOOP;
    clips[0].frames = loop_frames;
    clips[0].frame_count = 3U;
    clips[1].clip_id = 200U;
    clips[1].total_duration_ticks = 4U;
    clips[1].loop_mode = DAK_GAME_ANIMATION_PING_PONG;
    clips[1].frames = ping_frames;
    clips[1].frame_count = 3U;
    clips[2].clip_id = 300U;
    clips[2].total_duration_ticks = 3U;
    clips[2].loop_mode = DAK_GAME_ANIMATION_ONCE;
    clips[2].frames = once_frames;
    clips[2].frame_count = 2U;

    assert(dak_game_render_timeline_build(clips, 3U,
        NULL, 0U, NULL, 0U, NULL, 0U, NULL, 0U,
        &build_report) == DAK_GAME_BUFFER_TOO_SMALL);
    assert(build_report.required_clips == 3U);
    assert(build_report.required_frames == 8U);
    assert(build_report.required_parts == 1U);
    assert(build_report.required_entries == 9U);

    assert(dak_game_render_timeline_build(clips, 3U,
        timeline_clips, 3U, timeline_frames, 8U,
        timeline_parts, 1U, timeline_entries, 9U,
        &build_report) == DAK_GAME_OK);
    catalog.clips = timeline_clips;
    catalog.clip_count = 3U;
    catalog.frames = timeline_frames;
    catalog.frame_count = 8U;
    catalog.parts = timeline_parts;
    catalog.part_count = 1U;
    catalog.entries = timeline_entries;
    catalog.entry_count = 9U;
    assert(dak_game_render_timeline_catalog_validate(&catalog) == DAK_GAME_OK);

    memset(&track, 0, sizeof(track));
    track.clip_index = 0U;
    track.direction = 1;
    track.start_time_q16 = UINT64_C(100) * UINT64_C(65536);
    track.playback_rate_q16 = UINT32_C(65536);
    track.world_time_scale_q16 = UINT32_C(65536);
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(102) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 1U && resolved.completed == 0U);
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(109) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 0U);

    track.local_time_offset_q16 = UINT64_C(3) * UINT64_C(65536);
    track.world_time_scale_q16 = 0U;
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(110) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 1U);
    assert(resolved.local_time_q16 == UINT64_C(3) * UINT64_C(65536));

    track.local_time_offset_q16 = 0U;
    track.start_time_q16 = UINT64_C(100) * UINT64_C(65536);
    track.playback_rate_q16 = UINT32_C(131072);
    track.world_time_scale_q16 = UINT32_C(65536);
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(101) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 1U);

    track.clip_index = 1U;
    track.start_time_q16 = 0U;
    track.playback_rate_q16 = UINT32_C(65536);
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(3) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 5U);
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(4) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 4U);
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(6) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 3U);

    track.clip_index = 2U;
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(3) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 7U && resolved.completed == 1U);

    /* Reverse playback begins at the clip tail and finishes at its first frame. */
    track.direction = -1;
    track.local_time_offset_q16 = UINT64_C(3) * UINT64_C(65536);
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(1) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 7U && resolved.completed == 0U);
    assert(dak_game_render_timeline_resolve(&catalog, &track,
        UINT64_C(3) * UINT64_C(65536), &resolved) == DAK_GAME_OK);
    assert(resolved.frame_index == 6U && resolved.completed == 1U);

    track.direction = 1;
    memset(&actor, 0, sizeof(actor));
    actor.asset_id = 999U;
    actor.scale_x_q16 = Q16;
    actor.scale_y_q16 = Q16;
    actor.local_scale_x_q16 = Q16;
    actor.local_scale_y_q16 = Q16;
    assert(dak_game_render_expand_timeline_frame(&catalog, 1U, &actor,
        draw_records, 2U, &required) == DAK_GAME_OK);
    assert(required == 2U);
    assert(draw_records[0].asset_id == 20U);
    assert(draw_records[1].asset_id == 201U);
    assert(draw_records[0].palette_id == 5U);
    assert(draw_records[1].palette_id == 7U);
    assert(draw_records[0].draw_offset_x_q16 == 3 * Q16);
}

static void test_pose_expansion_keeps_composite_parts_aligned(void) {
    DakGameAnimationPart parts[2];
    DakGameAnimationPose pose;
    DakGameRenderSprite actor;
    DakGameRenderSprite output[3];
    size_t required = 0U;

    memset(parts, 0, sizeof(parts));
    parts[0].asset_id = 111U;
    parts[0].offset_x_q16 = Q16;
    parts[0].scale_x_q16 = Q16;
    parts[0].scale_y_q16 = Q16;
    parts[0].blend_mode = DAK_GAME_ANIMATION_BLEND_NORMAL;
    parts[0].layer = 1;
    parts[1].asset_id = 112U;
    parts[1].offset_y_q16 = 2 * Q16;
    parts[1].scale_x_q16 = Q16;
    parts[1].scale_y_q16 = Q16;
    parts[1].blend_mode = DAK_GAME_ANIMATION_BLEND_ADDITIVE;
    parts[1].layer = 2;

    memset(&pose, 0, sizeof(pose));
    pose.struct_size = (uint32_t)sizeof(pose);
    pose.abi_major = DAK_GAME_ANIMATION_ABI_MAJOR;
    pose.abi_minor = DAK_GAME_ANIMATION_ABI_MINOR;
    pose.clip_id = 77U;
    pose.parts = parts;
    pose.part_count = 2U;
    pose.palette_id = 9U;
    pose.draw_offset_x_q16 = 3 * Q16;
    pose.draw_offset_y_q16 = 4 * Q16;
    pose.layer = 5;

    memset(&actor, 0, sizeof(actor));
    actor.asset_id = 100U;
    actor.offset_x_q16 = 10 * Q16;
    actor.offset_y_q16 = 20 * Q16;
    actor.scale_x_q16 = Q16;
    actor.scale_y_q16 = Q16;
    actor.local_scale_x_q16 = Q16;
    actor.local_scale_y_q16 = Q16;
    actor.layer = 2;

    assert(dak_game_render_expand_pose(&actor, &pose, output, 3U, &required) == DAK_GAME_OK);
    assert(required == 2U);
    assert(output[0].asset_id == 111U);
    assert(output[1].asset_id == 112U);
    assert(output[0].layer == 8 && output[1].layer == 9);
    assert(output[0].draw_offset_x_q16 == 3 * Q16);
    assert(output[1].draw_offset_y_q16 == 4 * Q16);
    assert(output[0].offset_x_q16 == 11 * Q16);
    assert(output[1].offset_y_q16 == 22 * Q16);
    assert(output[1].blend_mode == DAK_RENDER_ADDITIVE);
    assert(output[0].palette_id == 9U && output[1].palette_id == 9U);
}

static void test_array_layers_batch_and_pixel_art(void) {
    DakGameRenderPage pages[2] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_OPAQUE, 1U),
        page_make(2U, 1U, DAK_RENDER_ALPHA_OPAQUE, 1U)
    };
    DakGameRenderFrame frames[3] = {
        frame_make(10U, 1U, 0U, DAK_RENDER_FRAME_PIXEL_ART),
        frame_make(20U, 2U, 24U, DAK_RENDER_FRAME_PIXEL_ART),
        frame_make(99U, 1U, 48U, DAK_RENDER_FRAME_PIXEL_ART)
    };
    DakGameRenderCatalog cat = {frames, 3U, pages, 2U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite sprites[2] = {
        sprite_make(20U, DAK_RENDER_OPAQUE, 0, 2U),
        sprite_make(10U, DAK_RENDER_OPAQUE, 0, 1U)
    };
    DakGameRenderSortKey keys[2], scratch[2];
    DakGameSpriteInstance instances[2];
    DakGameRenderBatch batches[2];
    DakGameRenderReport report;
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    assert(dak_game_render_build_frame(&cat, &cfg, sprites, 2U, keys, 2U, scratch, 2U,
        instances, 2U, batches, 2U, &report) == DAK_GAME_OK);
    assert(report.instance_count == 2U && report.batch_count == 1U);
    assert(instances[0].texture_layer == 0U && instances[1].texture_layer == 1U);
    assert(instances[0].sampler == DAK_RENDER_NEAREST);

    sprites[0].flags |= DAK_RENDER_SPRITE_PIXEL_SNAP;
    sprites[0].world_x_q16 = INT32_C(98304); /* 1.5 pixels */
    assert(dak_game_render_build_frame(&cat, &cfg, sprites, 2U, keys, 2U, scratch, 2U,
        instances, 2U, batches, 2U, &report) == DAK_GAME_OK);
    assert(instances[1].world_x_q16 == INT32_C(131072));
}

static void test_translucency_premult_and_uv_centres(void) {
    DakGameRenderPage pages[2] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_PREMULTIPLIED, 1U),
        page_make(2U, 1U, DAK_RENDER_ALPHA_PREMULTIPLIED, 1U)
    };
    DakGameRenderFrame frames[3] = {
        frame_make(10U, 1U, 0U, 0U), frame_make(20U, 2U, 24U, 0U),
        frame_make(99U, 1U, 48U, 0U)
    };
    DakGameRenderCatalog cat = {frames, 3U, pages, 2U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite sprites[2] = {
        sprite_make(10U, DAK_RENDER_PREMULTIPLIED, 5 * Q16, 1U),
        sprite_make(20U, DAK_RENDER_PREMULTIPLIED, 20 * Q16, 2U)
    };
    DakGameRenderSortKey keys[2], scratch[2];
    DakGameSpriteInstance instances[2];
    DakGameRenderBatch batches[2];
    DakGameRenderReport report;
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    assert(dak_game_render_build_frame(&cat, &cfg, sprites, 2U, keys, 2U, scratch, 2U,
        instances, 2U, batches, 2U, &report) == DAK_GAME_OK);
    assert(instances[0].texture_layer == 1U);
    /* Linear UVs address the first/last texel centres, not atlas rectangle edges. */
    assert(instances[0].u0_q16 > 0 && instances[0].u1_q16 < Q16);
    assert(instances[0].u0_q16 == 6272);
    assert(instances[0].u1_q16 == 10112);
    assert(report.translucent_count == 2U && report.batch_count == 1U);
}

static void test_indexed_palette_pages_never_filter_index_values(void) {
    DakGameRenderPage pages[1] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_PREMULTIPLIED, 1U)
    };
    DakGameRenderFrame frames[2] = {
        frame_make(10U, 1U, 0U, 0U),
        frame_make(99U, 1U, 32U, 0U)
    };
    DakGameRenderCatalog cat = {frames, 2U, pages, 1U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite sprite = sprite_make(10U, DAK_RENDER_PREMULTIPLIED, 0, 1U);
    DakGameRenderSortKey key[1], scratch[1];
    DakGameSpriteInstance instance[1];
    DakGameRenderBatch batch[1];
    DakGameRenderReport report;

    pages[0].pixel_format = DAK_RENDER_PIXEL_INDEX8;
    frames[0].palette_id = 6U;
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    sprite.sampler = DAK_RENDER_LINEAR;
    assert(dak_game_render_build_frame(&cat, &cfg, &sprite, 1U, key, 1U,
        scratch, 1U, instance, 1U, batch, 1U, &report) == DAK_GAME_OK);
    assert(instance[0].sampler == DAK_RENDER_NEAREST);
    assert(instance[0].palette_id == 6U);

    sprite.palette_id = 9U;
    assert(dak_game_render_build_frame(&cat, &cfg, &sprite, 1U, key, 1U,
        scratch, 1U, instance, 1U, batch, 1U, &report) == DAK_GAME_OK);
    assert(instance[0].palette_id == 9U);
}

static void test_mip_sampling_requires_mip_safe_atlas_frame(void) {
    DakGameRenderPage pages[1] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_PREMULTIPLIED, 1U)
    };
    DakGameRenderFrame frames[2] = {
        frame_make(10U, 1U, 0U, 0U),
        frame_make(99U, 1U, 32U, 0U)
    };
    DakGameRenderCatalog cat = {frames, 2U, pages, 1U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite sprite = sprite_make(10U, DAK_RENDER_PREMULTIPLIED, 0, 1U);
    DakGameRenderSortKey key[1], scratch[1];
    DakGameSpriteInstance instance[1];
    DakGameRenderBatch batch[1];
    DakGameRenderReport report;

    pages[0].mip_levels = 4U;
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    sprite.sampler = DAK_RENDER_LINEAR_MIPMAP;
    assert(dak_game_render_build_frame(&cat, &cfg, &sprite, 1U, key, 1U,
        scratch, 1U, instance, 1U, batch, 1U, &report) == DAK_GAME_INVALID_ARGUMENT);

    frames[0].flags = DAK_RENDER_FRAME_MIP_SAFE;
    frames[0].extrusion_pixels = 2U;
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    assert(dak_game_render_build_frame(&cat, &cfg, &sprite, 1U, key, 1U,
        scratch, 1U, instance, 1U, batch, 1U, &report) == DAK_GAME_OK);

    pages[0].alpha_mode = DAK_RENDER_ALPHA_OPAQUE;
    assert(dak_game_render_build_frame(&cat, &cfg, &sprite, 1U, key, 1U,
        scratch, 1U, instance, 1U, batch, 1U, &report) == DAK_GAME_INVALID_ARGUMENT);
}

static void test_layer_order_survives_texture_batching(void) {
    DakGameRenderPage pages[2] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_OPAQUE, 1U),
        page_make(2U, 0U, DAK_RENDER_ALPHA_OPAQUE, 1U)
    };
    DakGameRenderFrame frames[3] = {
        frame_make(10U, 1U, 0U, 0U),
        frame_make(20U, 2U, 24U, 0U),
        frame_make(99U, 1U, 48U, 0U)
    };
    DakGameRenderCatalog cat = {frames, 3U, pages, 2U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite sprites[2] = {
        sprite_make(10U, DAK_RENDER_OPAQUE, 0, 1U),
        sprite_make(20U, DAK_RENDER_OPAQUE, 0, 2U)
    };
    DakGameRenderSortKey keys[2], scratch[2];
    DakGameSpriteInstance instances[2];
    DakGameRenderBatch batches[2];
    DakGameRenderReport report;

    pages[0].texture_set_id = 9U;
    pages[1].texture_set_id = 2U;
    sprites[0].layer = 5;
    sprites[1].layer = 1;
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    assert(dak_game_render_build_frame(&cat, &cfg, sprites, 2U, keys, 2U,
        scratch, 2U, instances, 2U, batches, 2U, &report) == DAK_GAME_OK);
    /* Earlier authored layer must render first, even across texture arrays. */
    assert(instances[0].layer == 1 && instances[1].layer == 5);
    assert(report.batch_count == 2U);
}

static void test_translucent_order_is_not_broken_by_texture_batching(void) {
    DakGameRenderPage pages[2] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_PREMULTIPLIED, 1U),
        page_make(2U, 0U, DAK_RENDER_ALPHA_PREMULTIPLIED, 1U)
    };
    DakGameRenderFrame frames[3] = {
        frame_make(10U, 1U, 0U, 0U),
        frame_make(20U, 2U, 24U, 0U),
        frame_make(99U, 1U, 48U, 0U)
    };
    DakGameRenderCatalog cat = {frames, 3U, pages, 2U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite sprites[2] = {
        sprite_make(10U, DAK_RENDER_PREMULTIPLIED, 10 * Q16, 1U),
        sprite_make(20U, DAK_RENDER_PREMULTIPLIED, 10 * Q16, 2U)
    };
    DakGameRenderSortKey keys[2], scratch[2];
    DakGameSpriteInstance instances[2];
    DakGameRenderBatch batches[2];
    DakGameRenderReport report;

    /* Texture-set order intentionally conflicts with the submitted order. */
    pages[0].texture_set_id = 9U;
    pages[1].texture_set_id = 2U;
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);

    assert(dak_game_render_build_frame(&cat, &cfg, sprites, 2U, keys, 2U,
        scratch, 2U, instances, 2U, batches, 2U, &report) == DAK_GAME_OK);
    assert(instances[0].resolved_asset_id == 10U);
    assert(instances[1].resolved_asset_id == 20U);
    assert(report.batch_count == 2U);

    sprites[0].depth_q16 = 5 * Q16;
    sprites[1].depth_q16 = 20 * Q16;
    assert(dak_game_render_build_frame(&cat, &cfg, sprites, 2U, keys, 2U,
        scratch, 2U, instances, 2U, batches, 2U, &report) == DAK_GAME_OK);
    assert(instances[0].resolved_asset_id == 20U);
    assert(instances[1].resolved_asset_id == 10U);

    sprites[0].layer = 1;
    sprites[1].layer = 2;
    sprites[0].depth_q16 = 0;
    sprites[1].depth_q16 = INT32_MAX;
    assert(dak_game_render_build_frame(&cat, &cfg, sprites, 2U, keys, 2U,
        scratch, 2U, instances, 2U, batches, 2U, &report) == DAK_GAME_OK);
    assert(instances[0].resolved_asset_id == 10U);
    assert(instances[1].resolved_asset_id == 20U);
}

static void test_layer_order_is_preserved_across_blend_passes(void) {
    DakGameRenderPage pages[2] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_OPAQUE, 1U),
        page_make(2U, 0U, DAK_RENDER_ALPHA_PREMULTIPLIED, 1U)
    };
    DakGameRenderFrame frames[3] = {
        frame_make(10U, 1U, 0U, 0U),
        frame_make(20U, 2U, 24U, 0U),
        frame_make(99U, 1U, 48U, 0U)
    };
    DakGameRenderCatalog cat = {frames, 3U, pages, 2U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite sprites[2] = {
        sprite_make(10U, DAK_RENDER_OPAQUE, 0, 1U),
        sprite_make(20U, DAK_RENDER_PREMULTIPLIED, INT32_MAX, 2U)
    };
    DakGameRenderSortKey keys[2], scratch[2];
    DakGameSpriteInstance instances[2];
    DakGameRenderBatch batches[2];
    DakGameRenderReport report;

    pages[0].texture_set_id = 9U;
    pages[1].texture_set_id = 2U;
    sprites[0].layer = 5; /* opaque foreground */
    sprites[1].layer = 1; /* transparent background */
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    assert(dak_game_render_build_frame(&cat, &cfg, sprites, 2U, keys, 2U,
        scratch, 2U, instances, 2U, batches, 2U, &report) == DAK_GAME_OK);

    /* Authored layer order must win even when the blend pass and texture set differ. */
    assert(instances[0].resolved_asset_id == 20U);
    assert(instances[1].resolved_asset_id == 10U);
    assert(report.batch_count == 2U);
}

static void test_missing_page_uses_fallback_and_reports_capacity(void) {
    DakGameRenderPage pages[2] = {
        page_make(1U, 0U, DAK_RENDER_ALPHA_PREMULTIPLIED, 0U),
        page_make(2U, 1U, DAK_RENDER_ALPHA_PREMULTIPLIED, 1U)
    };
    DakGameRenderFrame frames[2] = {
        frame_make(10U, 1U, 0U, 0U),
        frame_make(99U, 2U, 32U, DAK_RENDER_FRAME_PIXEL_ART)
    };
    DakGameRenderCatalog cat = {frames, 2U, pages, 2U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite s = sprite_make(10U, DAK_RENDER_PREMULTIPLIED, 0, 1U);
    DakGameRenderSortKey key[1], scratch[1];
    DakGameRenderReport report;
    cfg.allow_unknown_placeholder = 1U;
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    assert(dak_game_render_build_frame(&cat, &cfg, &s, 1U, key, 1U, scratch, 1U,
        NULL, 0U, NULL, 0U, &report) == DAK_GAME_BUFFER_TOO_SMALL);
    assert(report.placeholder_count == 1U && report.required_instances == 1U);
    assert(report.required_batches == 1U);
}

static void test_large_instance_stream_batches_without_growth(void) {
    const size_t count = 4096U;
    DakGameRenderPage pages[1] = {page_make(1U, 0U, DAK_RENDER_ALPHA_OPAQUE, 1U)};
    DakGameRenderFrame frames[2] = {
        frame_make(10U, 1U, 0U, DAK_RENDER_FRAME_PIXEL_ART),
        frame_make(99U, 1U, 32U, DAK_RENDER_FRAME_PIXEL_ART)
    };
    DakGameRenderCatalog cat = {frames, 2U, pages, 1U, 99U};
    DakGameRenderConfig cfg = config_make();
    DakGameRenderSprite *sprites = (DakGameRenderSprite *)calloc(count, sizeof(*sprites));
    DakGameRenderSortKey *keys = (DakGameRenderSortKey *)calloc(count, sizeof(*keys));
    DakGameRenderSortKey *scratch = (DakGameRenderSortKey *)calloc(count, sizeof(*scratch));
    DakGameSpriteInstance *instances = (DakGameSpriteInstance *)calloc(count, sizeof(*instances));
    DakGameRenderBatch *batches = (DakGameRenderBatch *)calloc(count, sizeof(*batches));
    DakGameRenderReport report;

    assert(sprites != NULL && keys != NULL && scratch != NULL &&
           instances != NULL && batches != NULL);
    assert(dak_game_render_catalog_validate(&cat) == DAK_GAME_OK);
    for (size_t i = 0U; i < count; ++i) {
        sprites[i] = sprite_make(10U, DAK_RENDER_OPAQUE, 0, (uint64_t)i + 1U);
        sprites[i].world_x_q16 = (int32_t)((i % 128U) * (size_t)Q16);
        sprites[i].world_y_q16 = (int32_t)((i / 128U) * (size_t)Q16);
    }

    assert(dak_game_render_build_frame(&cat, &cfg, sprites, count, keys, count,
        scratch, count, instances, count, batches, count, &report) == DAK_GAME_OK);
    assert(report.instance_count == count);
    assert(report.batch_count == 1U);
    assert(report.placeholder_count == 0U);
    assert(instances[0].sampler == DAK_RENDER_NEAREST);
    assert(instances[count - 1U].asset_id == 10U);

    free(batches);
    free(instances);
    free(scratch);
    free(keys);
    free(sprites);
}

int main(void) {
    test_time_based_animation_timeline_build_resolve_and_expand();
    test_catalog_validation_checks_static_tables();
    test_pose_expansion_keeps_composite_parts_aligned();
    test_array_layers_batch_and_pixel_art();
    test_large_instance_stream_batches_without_growth();
    test_translucency_premult_and_uv_centres();
    test_indexed_palette_pages_never_filter_index_values();
    test_mip_sampling_requires_mip_safe_atlas_frame();
    test_layer_order_survives_texture_batching();
    test_layer_order_is_preserved_across_blend_passes();
    test_translucent_order_is_not_broken_by_texture_batching();
    test_missing_page_uses_fallback_and_reports_capacity();
    puts("DAK_GAME_RENDER_V1:PASS");
    return 0;
}
