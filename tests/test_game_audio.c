#include "dak/game/audio.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static DakGameAudioCue make_cue(uint64_t sequence, uint64_t tick, uint64_t asset,
                                uint32_t volume, int32_t pan, uint8_t priority, uint8_t loop)
{
    DakGameAudioCue cue;
    memset(&cue, 0, sizeof(cue));
    cue.struct_size = (uint32_t)sizeof(cue);
    cue.sequence = sequence;
    cue.tick_index = tick;
    cue.asset_id = asset;
    cue.entity_index = UINT32_MAX;
    cue.volume_permille = volume;
    cue.pan_permille = pan;
    cue.priority = priority;
    cue.bus_id = DAK_GAME_AUDIO_BUS_COMBAT;
    cue.loop = loop;
    return cue;
}

static void register_mono(DakGameAudioEngine *engine, uint64_t id, const int16_t *samples, uint64_t frames)
{
    DakGameAudioClip clip;
    memset(&clip, 0, sizeof(clip));
    clip.struct_size = (uint32_t)sizeof(clip);
    clip.sample_rate_hz = 48000U;
    clip.asset_id = id;
    clip.samples = samples;
    clip.frame_count = frames;
    clip.channels = 1U;
    assert(dak_game_audio_register_clip(engine, &clip) == DAK_GAME_AUDIO_OK);
}

static void test_mix_pan_and_bus(void)
{
    const int16_t pcm[] = {10000, 5000, -5000};
    DakGameAudioConfig config = dak_game_audio_default_config();
    config.voice_capacity = 2U;
    DakGameAudioEngine *engine = dak_game_audio_create(&config);
    assert(engine != NULL);
    register_mono(engine, 11U, pcm, 3U);

    DakGameAudioCue cue = make_cue(1U, 1U, 11U, 500U, 0, 20U, 0U);
    assert(dak_game_audio_enqueue(engine, &cue) == DAK_GAME_AUDIO_OK);
    int16_t output[6] = {0};
    assert(dak_game_audio_render(engine, output, 3U) == DAK_GAME_AUDIO_OK);
    assert(output[0] == 5000 && output[1] == 5000);
    assert(output[2] == 2500 && output[3] == 2500);
    assert(output[4] == -2500 && output[5] == -2500);

    cue = make_cue(2U, 2U, 11U, 1000U, 1000, 20U, 0U);
    assert(dak_game_audio_enqueue(engine, &cue) == DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_set_bus_gain(engine, DAK_GAME_AUDIO_BUS_COMBAT, 500U) == DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_render(engine, output, 3U) == DAK_GAME_AUDIO_OK);
    assert(output[0] == 0 && output[1] == 5000);
    dak_game_audio_destroy(engine);
}

static void test_priority_loop_stop_and_stats(void)
{
    const int16_t quiet[] = {1000, 1000, 1000, 1000};
    const int16_t loud[] = {12000, 12000, 12000, 12000};
    DakGameAudioConfig config = dak_game_audio_default_config();
    config.voice_capacity = 1U;
    DakGameAudioEngine *engine = dak_game_audio_create(&config);
    assert(engine != NULL);
    register_mono(engine, 21U, quiet, 4U);
    register_mono(engine, 22U, loud, 4U);
    assert(dak_game_audio_enqueue(engine, &(DakGameAudioCue){
        (uint32_t)sizeof(DakGameAudioCue), 1000U, 1U, 1U, 21U, UINT32_MAX, 0U, 0, 10U, 2U, 1U, 0U
    }) == DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_enqueue(engine, &(DakGameAudioCue){
        (uint32_t)sizeof(DakGameAudioCue), 1000U, 2U, 1U, 22U, UINT32_MAX, 0U, 0, 20U, 2U, 1U, 0U
    }) == DAK_GAME_AUDIO_OK);

    int16_t output[8] = {0};
    assert(dak_game_audio_render(engine, output, 4U) == DAK_GAME_AUDIO_OK);
    assert(output[0] == 12000 && output[1] == 12000 && output[6] == 12000);
    DakGameAudioStats stats;
    assert(dak_game_audio_get_stats(engine, &stats) == DAK_GAME_AUDIO_OK);
    assert(stats.voices_stolen == 1U && stats.active_voices == 1U);
    assert(stats.cues_started == 2U && stats.frames_rendered == 4U);

    assert(dak_game_audio_stop_all(engine) == DAK_GAME_AUDIO_OK);
    memset(output, 0x7f, sizeof(output));
    assert(dak_game_audio_render(engine, output, 4U) == DAK_GAME_AUDIO_OK);
    for (size_t i = 0U; i < 8U; ++i) assert(output[i] == 0);
    assert(dak_game_audio_get_stats(engine, &stats) == DAK_GAME_AUDIO_OK);
    assert(stats.active_voices == 0U);
    dak_game_audio_destroy(engine);
}

static void test_validation_queue_and_registry_freeze(void)
{
    const int16_t pcm[] = {1000, 1000};
    DakGameAudioConfig config = dak_game_audio_default_config();
    config.command_capacity = 2U;
    DakGameAudioEngine *engine = dak_game_audio_create(&config);
    assert(engine != NULL);
    register_mono(engine, 31U, pcm, 2U);

    DakGameAudioCue cue = make_cue(1U, 2U, 31U, 1000U, 0, 1U, 0U);
    assert(dak_game_audio_enqueue(engine, &cue) == DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_enqueue(engine, &cue) == DAK_GAME_AUDIO_STALE_SEQUENCE);
    cue = make_cue(2U, 1U, 31U, 1000U, 0, 1U, 0U);
    assert(dak_game_audio_enqueue(engine, &cue) == DAK_GAME_AUDIO_STALE_SEQUENCE);
    cue = make_cue(2U, 2U, 31U, 1000U, 0, 1U, 0U);
    assert(dak_game_audio_enqueue(engine, &cue) == DAK_GAME_AUDIO_OK);
    cue = make_cue(3U, 3U, 31U, 1000U, 0, 1U, 0U);
    assert(dak_game_audio_enqueue(engine, &cue) == DAK_GAME_AUDIO_QUEUE_FULL);
    cue = make_cue(3U, 3U, 31U, 1000U, 1001, 1U, 0U);
    assert(dak_game_audio_enqueue(engine, &cue) == DAK_GAME_AUDIO_INVALID_ARGUMENT);
    assert(dak_game_audio_set_bus_gain(engine, DAK_GAME_AUDIO_BUS_UI, 1001U) == DAK_GAME_AUDIO_INVALID_ARGUMENT);
    assert(dak_game_audio_register_clip(engine, &(DakGameAudioClip){
        (uint32_t)sizeof(DakGameAudioClip), 48000U, 32U, pcm, 2U, 1U, 0U
    }) == DAK_GAME_AUDIO_INVALID_STATE);

    int16_t output[4] = {0};
    assert(dak_game_audio_render(engine, output, 2U) == DAK_GAME_AUDIO_OK);
    dak_game_audio_destroy(engine);
}

static void test_create_and_render_limits(void)
{
    DakGameAudioConfig config = dak_game_audio_default_config();
    config.command_capacity = 3U;
    assert(dak_game_audio_create(&config) == NULL);
    config = dak_game_audio_default_config();
    DakGameAudioEngine *engine = dak_game_audio_create(&config);
    assert(engine != NULL);
    int16_t output[2] = {1, 1};
    assert(dak_game_audio_render(engine, output, 0U) == DAK_GAME_AUDIO_INVALID_ARGUMENT);
    assert(output[0] == 1 && output[1] == 1);
    dak_game_audio_destroy(engine);
}

int main(void)
{
    test_mix_pan_and_bus();
    test_priority_loop_stop_and_stats();
    test_validation_queue_and_registry_freeze();
    test_create_and_render_limits();
    puts("dak-game-audio:PASS");
    return 0;
}
