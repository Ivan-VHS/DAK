#include "dak/audio/hyr_host.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

static void test_float_stream_lifecycle_and_generation(void) {
    HyrAudioEngine engine;
    DakHyrAudioHost host;
    DakHyrAudioHostStats stats;
    const DakHyrAudioHostConfig config = {48000u, 2u, 64u, 7u, DAK_HYR_AUDIO_F32};
    float samples[256], output[128];
    size_t i;
    for (i = 0u; i < 256u; ++i) samples[i] = 0.25f;
    assert(hyr_audio_init(&engine, (HyrAudioConfig){48000u, 64u, 8u, 2u}) == HYR_AUDIO_OK);
    assert(dak_hyr_audio_host_init(&host, &engine, config, NULL, 0u) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u) == DAK_HYR_AUDIO_HOST_NOT_RUNNING);
    assert(output[0] == 0.0f && output[127] == 0.0f);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_INVALID);
    assert(hyr_audio_play(&engine, (HyrAudioClip){samples, 256u, 48000u, 1u, 1u},
        (HyrAudioPlayParams){0u, 0u, 1.0f, 1.0f, 0.0f}) == HYR_AUDIO_OK);
    assert(dak_hyr_audio_host_render(&host, 8u, output, sizeof(output), 64u) == DAK_HYR_AUDIO_HOST_STALE_GENERATION);
    for (i = 0u; i < 128u; ++i) assert(output[i] == 0.0f);
    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u) == DAK_HYR_AUDIO_HOST_OK);
    assert(fabsf(output[126] - 0.25f) < 0.002f);
    assert(dak_hyr_audio_host_pause(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u) == DAK_HYR_AUDIO_HOST_NOT_RUNNING);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_close(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_INVALID);
    assert(dak_hyr_audio_host_stats_snapshot(&host, &stats) == DAK_HYR_AUDIO_HOST_OK);
    assert(stats.callbacks == 4u && stats.rendered_frames == 64u);
    assert(stats.silent_frames == 192u && stats.stale_callbacks == 1u);
}

static void test_s16_conversion_and_bounds(void) {
    HyrAudioEngine engine;
    DakHyrAudioHost host;
    float scratch[96], samples[96];
    int16_t output[96];
    size_t i;
    const DakHyrAudioHostConfig config = {48000u, 2u, 48u, 11u, DAK_HYR_AUDIO_S16};
    for (i = 0u; i < 96u; ++i) samples[i] = i % 2u == 0u ? -1.0f : 1.0f;
    assert(hyr_audio_init(&engine, (HyrAudioConfig){48000u, 48u, 2u, 2u}) == HYR_AUDIO_OK);
    assert(dak_hyr_audio_host_init(&host, &engine, config, scratch, 96u) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(hyr_audio_play(&engine, (HyrAudioClip){samples, 48u, 48000u, 2u, 1u},
        (HyrAudioPlayParams){0u, 0u, 1.0f, 1.0f, 0.0f}) == HYR_AUDIO_OK);
    assert(dak_hyr_audio_host_render(&host, 11u, output, sizeof(output), 48u) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_render(&host, 11u, output, sizeof(output), 48u) == DAK_HYR_AUDIO_HOST_OK);
    assert(output[94] == INT16_MIN && output[95] == INT16_MAX);
    assert(dak_hyr_audio_host_render(&host, 11u, output, sizeof(output) - 1u, 48u) == DAK_HYR_AUDIO_HOST_CAPACITY);
}

static void test_init_rejects_bad_scratch_and_format(void) {
    HyrAudioEngine engine;
    DakHyrAudioHost host;
    float scratch[8];
    assert(hyr_audio_init(&engine, (HyrAudioConfig){48000u, 64u, 2u, 2u}) == HYR_AUDIO_OK);
    assert(dak_hyr_audio_host_init(&host, &engine,
        (DakHyrAudioHostConfig){48000u, 2u, 64u, 1u, DAK_HYR_AUDIO_S16},
        scratch, 8u) == DAK_HYR_AUDIO_HOST_INVALID);
    assert(dak_hyr_audio_host_init(&host, &engine,
        (DakHyrAudioHostConfig){48000u, 2u, 64u, 1u, (DakHyrAudioFormat)99},
        NULL, 0u) == DAK_HYR_AUDIO_HOST_INVALID);
}

int main(void) {
    test_float_stream_lifecycle_and_generation();
    test_s16_conversion_and_bounds();
    test_init_rejects_bad_scratch_and_format();
    puts("DAK HYR audio host tests: PASS");
    return 0;
}
