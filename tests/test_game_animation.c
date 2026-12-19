#include "dak/game/animation.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define Q16 UINT64_C(65536)

static DakGameAnimationFrame frame_make(uint64_t asset, uint32_t duration,
                                        uint32_t palette, uint16_t phase) {
    DakGameAnimationFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.asset_id = asset;
    frame.duration_ticks = duration;
    frame.palette_id = palette;
    frame.support_x_q16 = (int32_t)(asset * 100U);
    frame.support_y_q16 = INT32_C(65536);
    frame.phase = phase;
    frame.flags = DAK_GAME_ANIMATION_FRAME_KEEP_SILHOUETTE;
    return frame;
}

static DakGameAnimationClip clip_make(const DakGameAnimationFrame *frames,
                                      size_t count, uint64_t total, uint64_t id,
                                      uint32_t loop_mode) {
    DakGameAnimationClip clip;
    memset(&clip, 0, sizeof(clip));
    clip.struct_size = (uint32_t)sizeof(clip);
    clip.abi_major = DAK_GAME_ANIMATION_ABI_MAJOR;
    clip.abi_minor = DAK_GAME_ANIMATION_ABI_MINOR;
    clip.clip_id = id;
    clip.total_duration_ticks = total;
    clip.loop_mode = loop_mode;
    clip.frames = frames;
    clip.frame_count = count;
    return clip;
}

static void test_unbounded_catalog_and_metadata(void) {
    const size_t count = 1024U;
    DakGameAnimationFrame *frames = (DakGameAnimationFrame *)calloc(count, sizeof(*frames));
    DakGameAnimationClip clip;
    DakGameAnimationPlayer player;
    DakGameAnimationPose pose;
    assert(frames != NULL);
    for (size_t i = 0U; i < count; ++i) {
        frames[i] = frame_make((uint64_t)i + 1U, 1U, (uint32_t)(i % 7U),
                               (uint16_t)(i % 6U));
    }
    clip = clip_make(frames, count, (uint64_t)count, UINT64_C(9001),
                     (uint32_t)DAK_GAME_ANIMATION_LOOP);
    assert(dak_game_animation_clip_validate(&clip) == DAK_GAME_OK);
    assert(dak_game_animation_player_init(&player) == DAK_GAME_OK);
    assert(dak_game_animation_play(&player, &clip, Q16) == DAK_GAME_OK);
    assert(dak_game_animation_advance(&player, &clip, 0U, Q16, &pose) == DAK_GAME_OK);
    assert(pose.asset_id == UINT64_C(1));
    assert(pose.palette_id == 0U);
    assert(pose.support_x_q16 == 100);
    assert(pose.flags == DAK_GAME_ANIMATION_FRAME_KEEP_SILHOUETTE);
    assert(dak_game_animation_advance(&player, &clip, 1023U, Q16, &pose) == DAK_GAME_OK);
    assert(pose.frame_index == 1023U);
    assert(dak_game_animation_advance(&player, &clip, 1U, Q16, &pose) == DAK_GAME_OK);
    assert(pose.frame_index == 0U);
    assert(pose.loop_count == 1U);
    free(frames);
}

static void test_time_dilation_hitstop_and_once(void) {
    DakGameAnimationFrame frames[3];
    DakGameAnimationClip clip;
    DakGameAnimationPlayer player;
    DakGameAnimationPose pose;
    frames[0] = frame_make(11U, 2U, 3U, DAK_GAME_ANIMATION_PHASE_ANTICIPATION);
    frames[1] = frame_make(12U, 1U, 4U, DAK_GAME_ANIMATION_PHASE_ACTIVE);
    frames[2] = frame_make(13U, 3U, 5U, DAK_GAME_ANIMATION_PHASE_RECOVERY);
    clip = clip_make(frames, 3U, 6U, 12U, (uint32_t)DAK_GAME_ANIMATION_ONCE);
    assert(dak_game_animation_player_init(&player) == DAK_GAME_OK);
    assert(dak_game_animation_play(&player, &clip, Q16) == DAK_GAME_OK);
    assert(dak_game_animation_advance(&player, &clip, 100U, 0U, &pose) == DAK_GAME_OK);
    assert(pose.frame_index == 0U);
    assert(dak_game_animation_advance(&player, &clip, 1U, Q16 / 2U, &pose) == DAK_GAME_OK);
    assert(pose.frame_index == 0U);
    assert(dak_game_animation_advance(&player, &clip, 2U, Q16, &pose) == DAK_GAME_OK);
    assert(pose.frame_index == 1U);
    assert(pose.phase == DAK_GAME_ANIMATION_PHASE_ACTIVE);
    assert(pose.palette_id == 4U);
    assert(dak_game_animation_advance(&player, &clip, 10U, Q16, &pose) == DAK_GAME_OK);
    assert(pose.frame_index == 2U);
    assert(pose.completed == 1U);
}

static void test_ping_pong_and_prefetch(void) {
    DakGameAnimationFrame frames[3];
    DakGameAnimationClip clip;
    DakGameAnimationPlayer player;
    DakGameAnimationPose pose;
    uint64_t ids[4] = {0U, 0U, 0U, 0U};
    size_t required = 0U;
    frames[0] = frame_make(21U, 1U, 0U, DAK_GAME_ANIMATION_PHASE_NEUTRAL);
    frames[1] = frame_make(22U, 1U, 0U, DAK_GAME_ANIMATION_PHASE_STARTUP);
    frames[2] = frame_make(23U, 1U, 0U, DAK_GAME_ANIMATION_PHASE_ACTIVE);
    clip = clip_make(frames, 3U, 3U, 21U, (uint32_t)DAK_GAME_ANIMATION_PING_PONG);
    assert(dak_game_animation_player_init(&player) == DAK_GAME_OK);
    assert(dak_game_animation_play(&player, &clip, Q16) == DAK_GAME_OK);
    assert(dak_game_animation_collect_prefetch(&player, &clip, 4U, ids, 3U,
                                                &required) == DAK_GAME_BUFFER_TOO_SMALL);
    assert(required == 4U);
    assert(dak_game_animation_collect_prefetch(&player, &clip, 4U, ids, 4U,
                                                &required) == DAK_GAME_OK);
    assert(ids[0] == 22U && ids[1] == 23U && ids[2] == 22U && ids[3] == 21U);
    assert(dak_game_animation_advance(&player, &clip, 4U, Q16, &pose) == DAK_GAME_OK);
    assert(pose.frame_index == 0U);
    assert(pose.loop_count == 1U);
}

static void test_invalid_clips_and_stale_identity(void) {
    DakGameAnimationFrame frames[1];
    DakGameAnimationClip clip;
    DakGameAnimationClip other;
    DakGameAnimationPlayer player;
    DakGameAnimationPose pose;
    frames[0] = frame_make(31U, 1U, 0U, DAK_GAME_ANIMATION_PHASE_NEUTRAL);
    clip = clip_make(frames, 1U, 1U, 31U, (uint32_t)DAK_GAME_ANIMATION_LOOP);
    assert(dak_game_animation_clip_validate(&clip) == DAK_GAME_OK);
    clip.total_duration_ticks = 2U;
    assert(dak_game_animation_clip_validate(&clip) == DAK_GAME_INVALID_ARGUMENT);
    clip.total_duration_ticks = 1U;
    assert(dak_game_animation_player_init(&player) == DAK_GAME_OK);
    assert(dak_game_animation_play(&player, &clip, Q16) == DAK_GAME_OK);
    other = clip;
    other.clip_id = 32U;
    assert(dak_game_animation_advance(&player, &other, 1U, Q16, &pose) == DAK_GAME_STALE_HANDLE);
}


static void test_advance_overflow_is_transactional(void) {
    DakGameAnimationFrame frame = frame_make(37U, 1U, 0U, DAK_GAME_ANIMATION_PHASE_NEUTRAL);
    DakGameAnimationClip clip = clip_make(&frame, 1U, 1U, 37U,
                                          (uint32_t)DAK_GAME_ANIMATION_LOOP);
    DakGameAnimationPlayer player;
    DakGameAnimationPlayer before;
    DakGameAnimationPose pose;

    assert(dak_game_animation_player_init(&player) == DAK_GAME_OK);
    assert(dak_game_animation_play(&player, &clip, Q16) == DAK_GAME_OK);
    before = player;
    assert(dak_game_animation_advance(&player, &clip, UINT64_MAX, Q16,
                                      &pose) == DAK_GAME_NUMERIC_OVERFLOW);
    assert(memcmp(&player, &before, sizeof(player)) == 0);
}

static void test_composite_frames_and_prefetch_assets(void) {
    DakGameAnimationPart parts[2];
    DakGameAnimationFrame frames[2];
    DakGameAnimationClip clip;
    DakGameAnimationPlayer player;
    DakGameAnimationPose pose;
    uint64_t ids[3] = {0U, 0U, 0U};
    size_t required = 0U;

    memset(parts, 0, sizeof(parts));
    parts[0].asset_id = 41U;
    parts[0].palette_id = 7U;
    parts[0].scale_x_q16 = INT32_C(65536);
    parts[0].scale_y_q16 = INT32_C(65536);
    parts[0].blend_mode = DAK_GAME_ANIMATION_BLEND_NORMAL;
    parts[0].layer = 1;
    parts[1].asset_id = 42U;
    parts[1].palette_id = 0U;
    parts[1].scale_x_q16 = INT32_C(65536);
    parts[1].scale_y_q16 = INT32_C(65536);
    parts[1].blend_mode = DAK_GAME_ANIMATION_BLEND_ADDITIVE;
    parts[1].layer = 2;

    frames[0] = frame_make(40U, 1U, 3U, DAK_GAME_ANIMATION_PHASE_STARTUP);
    frames[1] = frame_make(0U, 1U, 5U, DAK_GAME_ANIMATION_PHASE_ACTIVE);
    frames[1].parts = parts;
    frames[1].part_count = 2U;
    clip = clip_make(frames, 2U, 2U, 41U, (uint32_t)DAK_GAME_ANIMATION_LOOP);

    assert(dak_game_animation_player_init(&player) == DAK_GAME_OK);
    assert(dak_game_animation_play(&player, &clip, Q16) == DAK_GAME_OK);
    assert(dak_game_animation_advance(&player, &clip, 1U, Q16, &pose) == DAK_GAME_OK);
    assert(pose.asset_id == 0U);
    assert(pose.part_count == 2U);
    assert(pose.parts[0].asset_id == 41U);
    assert(pose.parts[1].layer == 2);
    assert(dak_game_animation_collect_prefetch(&player, &clip, 2U, ids, 2U,
                                                &required) == DAK_GAME_BUFFER_TOO_SMALL);
    assert(required == 3U);
    assert(dak_game_animation_collect_prefetch(&player, &clip, 2U, ids, 3U,
                                                &required) == DAK_GAME_OK);
    assert(ids[0] == 40U && ids[1] == 41U && ids[2] == 42U);
}

int main(void) {
    test_unbounded_catalog_and_metadata();
    test_time_dilation_hitstop_and_once();
    test_ping_pong_and_prefetch();
    test_invalid_clips_and_stale_identity();
    test_advance_overflow_is_transactional();
    test_composite_frames_and_prefetch_assets();
    puts("DAK_GAME_ANIMATION_V1:PASS");
    return 0;
}
