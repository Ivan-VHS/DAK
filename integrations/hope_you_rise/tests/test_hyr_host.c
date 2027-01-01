#include "dak/audio/hyr_host.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_stream_lifecycle_generation_and_end_of_source(void) {
    DakHyrAudioHost host;
    DakHyrAudioHostStats stats;
    const DakHyrAudioHostConfig config = {48000u, 2u, 64u, 7u, DAK_HYR_AUDIO_F32};
    float source[256];
    float output[128];
    size_t index;

    for (index = 0u; index < 256u; ++index) source[index] = 0.25f;
    assert(dak_hyr_audio_host_init(&host, config) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_set_source(&host, (DakHyrPcmSource){
        source, sizeof(source), 128u, 48000u, 2u, DAK_HYR_AUDIO_F32, 0u
    }) == DAK_HYR_AUDIO_HOST_OK);

    memset(output, 0x5a, sizeof(output));
    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u)
        == DAK_HYR_AUDIO_HOST_NOT_RUNNING);
    assert(output[0] == 0.0f && output[127] == 0.0f);

    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_INVALID);
    assert(dak_hyr_audio_host_render(&host, 8u, output, sizeof(output), 64u)
        == DAK_HYR_AUDIO_HOST_STALE_GENERATION);
    for (index = 0u; index < 128u; ++index) assert(output[index] == 0.0f);

    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u)
        == DAK_HYR_AUDIO_HOST_OK);
    for (index = 0u; index < 128u; ++index) assert(output[index] == 0.25f);
    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u)
        == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u)
        == DAK_HYR_AUDIO_HOST_SOURCE_FINISHED);
    for (index = 0u; index < 128u; ++index) assert(output[index] == 0.0f);

    assert(dak_hyr_audio_host_pause(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_set_source(&host, (DakHyrPcmSource){
        source, sizeof(source), 128u, 48000u, 2u, DAK_HYR_AUDIO_F32, 1u
    }) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u)
        == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_render(&host, 7u, output, sizeof(output), 64u)
        == DAK_HYR_AUDIO_HOST_OK);
    assert(output[0] == 0.25f && output[127] == 0.25f);
    assert(dak_hyr_audio_host_close(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_INVALID);
    assert(dak_hyr_audio_host_stats_snapshot(&host, &stats) == DAK_HYR_AUDIO_HOST_OK);
    assert(stats.stale_callbacks == 1u);
    assert(stats.rendered_frames == 4u * 64u);
    assert(stats.silent_frames == 64u + 128u);
}

static void test_s16_conversion_and_output_bounds(void) {
    DakHyrAudioHost host;
    const float source[] = {-1.0f, 1.0f, -0.5f, 0.5f};
    int16_t output[4] = {0};
    const DakHyrAudioHostConfig config = {48000u, 2u, 2u, 11u, DAK_HYR_AUDIO_S16};

    assert(dak_hyr_audio_host_init(&host, config) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_set_source(&host, (DakHyrPcmSource){
        source, sizeof(source), 2u, 48000u, 2u, DAK_HYR_AUDIO_F32, 0u
    }) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_render(&host, 11u, output, sizeof(output), 2u)
        == DAK_HYR_AUDIO_HOST_OK);
    assert(output[0] == INT16_MIN && output[1] == INT16_MAX);
    assert(output[2] == -16384 && output[3] == 16383);
    assert(dak_hyr_audio_host_render(&host, 11u, output, sizeof(output) - 1u, 2u)
        == DAK_HYR_AUDIO_HOST_CAPACITY);
}

static void test_source_contract_and_capability_rejection(void) {
    DakHyrAudioHost host;
    float source[4] = {0.0f};
    const DakHyrAudioHostConfig config = {48000u, 2u, 2u, 12u, DAK_HYR_AUDIO_F32};
    assert(dak_hyr_audio_host_init(&host, config) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_set_source(&host, (DakHyrPcmSource){
        source, sizeof(source) - 1u, 2u, 48000u, 2u, DAK_HYR_AUDIO_F32, 0u
    }) == DAK_HYR_AUDIO_HOST_CAPACITY);
    assert(dak_hyr_audio_host_set_source(&host, (DakHyrPcmSource){
        source, sizeof(source), 2u, 44100u, 2u, DAK_HYR_AUDIO_F32, 0u
    }) == DAK_HYR_AUDIO_HOST_INVALID);
    assert(dak_hyr_audio_host_set_source(&host, (DakHyrPcmSource){
        source, sizeof(source), 2u, 48000u, 2u, (DakHyrAudioFormat)99, 0u
    }) == DAK_HYR_AUDIO_HOST_CAPACITY);
    assert(dak_hyr_audio_host_start(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_set_source(&host, (DakHyrPcmSource){
        source, sizeof(source), 2u, 48000u, 2u, DAK_HYR_AUDIO_F32, 0u
    }) == DAK_HYR_AUDIO_HOST_NOT_RUNNING);
    assert(dak_hyr_audio_host_fault(&host) == DAK_HYR_AUDIO_HOST_OK);
    assert(dak_hyr_audio_host_set_source(&host, (DakHyrPcmSource){
        source, sizeof(source), 2u, 48000u, 2u, DAK_HYR_AUDIO_F32, 0u
    }) == DAK_HYR_AUDIO_HOST_NOT_RUNNING);
}

int main(void) {
    test_stream_lifecycle_generation_and_end_of_source();
    test_s16_conversion_and_output_bounds();
    test_source_contract_and_capability_rejection();
    puts("DAK HopeYouRise PCM output host tests: PASS");
    return 0;
}
