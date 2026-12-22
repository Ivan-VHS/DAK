#include "dak/audio/game_audio.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct AudioFixture {
    DakGameAudioEngine engine;
    DakGameAudioConfig config;
    float effects[DAK_GAME_AUDIO_BUS_COUNT * DAK_GAME_AUDIO_EFFECT_LINES * 2U * 4800U];
} AudioFixture;

static void fixture_init(AudioFixture *fixture, uint32_t profile_id,
                         uint32_t rate, uint32_t channels, int with_effects) {
    memset(fixture, 0, sizeof(*fixture));
    fixture->config.struct_size = (uint32_t)sizeof(fixture->config);
    fixture->config.abi_major = DAK_GAME_AUDIO_ABI_MAJOR;
    fixture->config.abi_minor = DAK_GAME_AUDIO_ABI_MINOR;
    fixture->config.profile_id = profile_id;
    fixture->config.sample_rate_hz = rate;
    fixture->config.output_channels = channels;
    fixture->config.max_block_frames = 256U;
    fixture->config.max_voices = 8U;
    fixture->config.master_gain = 1.0f;
    if (with_effects != 0) {
        fixture->config.effect_memory_frames = 4800U;
        fixture->config.effect_memory = fixture->effects;
        fixture->config.effect_memory_floats =
            sizeof(fixture->effects) / sizeof(fixture->effects[0]);
    }
    assert(dak_game_audio_init(&fixture->engine, &fixture->config) == DAK_GAME_AUDIO_OK);
}

static DakGameAudioPlayParams default_play(void) {
    DakGameAudioPlayParams params;
    params.bus = DAK_GAME_AUDIO_BUS_SFX;
    params.priority = 100U;
    params.gain = 1.0f;
    params.pan = 0.0f;
    params.pitch = 1.0f;
    return params;
}

static void test_platform_profiles_are_explicit_and_bounded(void) {
    DakGameAudioProfile profile;
    assert(dak_game_audio_profile_get(DAK_GAME_AUDIO_PROFILE_ARCADE_8BIT_MONO,
                                      &profile) == DAK_GAME_AUDIO_OK);
    assert(profile.sample_rate_hz == 22050U && profile.channels == 1U);
    assert(profile.bit_depth == 8U && profile.bandwidth_hz == 9500U);
    assert(dak_game_audio_profile_get(DAK_GAME_AUDIO_PROFILE_MODERN_CONSOLE_51,
                                      &profile) == DAK_GAME_AUDIO_OK);
    assert(profile.sample_rate_hz == 48000U && profile.channels == 6U);
    assert(profile.bit_depth == 24U);
    assert(dak_game_audio_profile_get(999U, &profile) ==
           DAK_GAME_AUDIO_UNSUPPORTED_PROFILE);
    assert(dak_game_audio_profile_get(DAK_GAME_AUDIO_PROFILE_CD_ERA_44K,
                                      NULL) == DAK_GAME_AUDIO_INVALID_ARGUMENT);
}

static void test_init_rejects_device_profile_mismatch_and_bad_limits(void) {
    AudioFixture fixture;
    memset(&fixture, 0, sizeof(fixture));
    fixture.config.struct_size = (uint32_t)sizeof(fixture.config);
    fixture.config.abi_major = DAK_GAME_AUDIO_ABI_MAJOR;
    fixture.config.profile_id = DAK_GAME_AUDIO_PROFILE_CD_ERA_44K;
    fixture.config.sample_rate_hz = 48000U;
    fixture.config.output_channels = 2U;
    fixture.config.max_block_frames = 128U;
    fixture.config.max_voices = 8U;
    fixture.config.master_gain = 1.0f;
    assert(dak_game_audio_init(&fixture.engine, &fixture.config) ==
           DAK_GAME_AUDIO_FORMAT_MISMATCH);
    fixture.config.sample_rate_hz = 44100U;
    fixture.config.max_block_frames = DAK_GAME_AUDIO_MAX_BLOCK_FRAMES + 1U;
    assert(dak_game_audio_init(&fixture.engine, &fixture.config) ==
           DAK_GAME_AUDIO_INVALID_ARGUMENT);
}

static void test_music_and_sfx_render_through_voice_mixer(void) {
    AudioFixture fixture;
    static const float music_samples[] = {
        0.25f, 0.25f, 0.25f, 0.25f,
        0.25f, 0.25f, 0.25f, 0.25f
    };
    static const float sfx_samples[] = {
        0.75f, -0.75f, 0.75f, -0.75f,
        0.75f, -0.75f, 0.75f, -0.75f
    };
    DakGameAudioClip music = {music_samples, 8U, 96000U, 1U, 0U, 0U, 1U, 0U};
    DakGameAudioClip sfx = {sfx_samples, 4U, 96000U, 2U, 0U, 0U, 0U, 0U};
    DakGameAudioPlayParams play = default_play();
    float output[8U * 2U];
    uint64_t music_id = 0U;
    uint64_t sfx_id = 0U;
    fixture_init(&fixture, DAK_GAME_AUDIO_PROFILE_NATIVE_STUDIO_96K,
                 96000U, 2U, 0);

    play.bus = DAK_GAME_AUDIO_BUS_MUSIC;
    assert(dak_game_audio_play(&fixture.engine, &music, &play, &music_id) ==
           DAK_GAME_AUDIO_OK);
    play.bus = DAK_GAME_AUDIO_BUS_SFX;
    play.pan = -0.5f;
    assert(dak_game_audio_play(&fixture.engine, &sfx, &play, &sfx_id) ==
           DAK_GAME_AUDIO_OK);
    assert(music_id != 0U && sfx_id > music_id);
    memset(output, 0, sizeof(output));
    assert(dak_game_audio_render_f32(&fixture.engine, output, 8U) == DAK_GAME_AUDIO_OK);
    {
        int nonzero = 0;
        for (size_t index = 0U; index < sizeof(output) / sizeof(output[0]); ++index) {
            assert(isfinite(output[index]));
            if (fabsf(output[index]) > 0.0001f) nonzero = 1;
        }
        assert(nonzero != 0);
    }
    assert(dak_game_audio_stop(&fixture.engine, music_id) == DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_stop_all(&fixture.engine) == DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_render_f32(&fixture.engine, output, 8U) == DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_shutdown(&fixture.engine) == DAK_GAME_AUDIO_OK);
}

static void test_looping_clip_and_block_budget(void) {
    AudioFixture fixture;
    static const float samples[] = {0.2f, 0.4f, 0.6f, 0.8f};
    DakGameAudioClip clip = {samples, 4U, 96000U, 1U, 1U, 4U, 1U, 0U};
    DakGameAudioPlayParams play = default_play();
    float output[257U * 2U];
    uint64_t voice_id = 0U;
    fixture_init(&fixture, DAK_GAME_AUDIO_PROFILE_NATIVE_STUDIO_96K,
                 96000U, 2U, 0);
    assert(dak_game_audio_play(&fixture.engine, &clip, &play, &voice_id) ==
           DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_render_f32(&fixture.engine, output, 257U) ==
           DAK_GAME_AUDIO_BUFFER_TOO_SMALL);
    assert(dak_game_audio_render_f32(&fixture.engine, output, 256U) == DAK_GAME_AUDIO_OK);
    assert(dak_game_audio_shutdown(&fixture.engine) == DAK_GAME_AUDIO_OK);
}

static void test_effect_memory_and_parameters_are_checked(void) {
    AudioFixture fixture;
    DakGameAudioBusParams params;
    const size_t required = dak_game_audio_effect_memory_required(2U, 4800U);
    fixture_init(&fixture, DAK_GAME_AUDIO_PROFILE_NATIVE_STUDIO_96K,
                 96000U, 2U, 1);
    assert(required == sizeof(fixture.effects) / sizeof(fixture.effects[0]));
    memset(&params, 0, sizeof(params));
    params.gain = 1.0f;
    params.compressor_threshold = 0.9f;
    params.compressor_ratio = 1.0f;
    params.delay_ms = 40.0f;
    params.delay_feedback = 0.25f;
    params.delay_wet = 0.2f;
    params.reverb_wet = 0.3f;
    params.reverb_decay = 0.7f;
    assert(dak_game_audio_set_bus(&fixture.engine, DAK_GAME_AUDIO_BUS_MUSIC,
                                  &params) == DAK_GAME_AUDIO_OK);
    params.delay_wet = 0.8f;
    params.reverb_wet = 0.4f;
    assert(dak_game_audio_set_bus(&fixture.engine, DAK_GAME_AUDIO_BUS_MUSIC,
                                  &params) == DAK_GAME_AUDIO_INVALID_ARGUMENT);
    params.delay_wet = 0.2f;
    params.reverb_wet = 0.3f;
    params.delay_ms = 0.0001f;
    assert(dak_game_audio_set_bus(&fixture.engine, DAK_GAME_AUDIO_BUS_MUSIC,
                                  &params) == DAK_GAME_AUDIO_INVALID_ARGUMENT);
    assert(dak_game_audio_shutdown(&fixture.engine) == DAK_GAME_AUDIO_OK);
}

static void test_queue_capacity_is_bounded_without_losing_sequence(void) {
    AudioFixture fixture;
    static const float samples[] = {0.0f, 0.0f};
    DakGameAudioClip clip = {samples, 2U, 96000U, 1U, 0U, 0U, 0U, 0U};
    DakGameAudioPlayParams play = default_play();
    uint64_t voice_id = 0U;
    fixture_init(&fixture, DAK_GAME_AUDIO_PROFILE_NATIVE_STUDIO_96K,
                 96000U, 2U, 0);
    for (uint32_t index = 0U; index < DAK_GAME_AUDIO_COMMAND_CAPACITY; ++index) {
        assert(dak_game_audio_play(&fixture.engine, &clip, &play, &voice_id) ==
               DAK_GAME_AUDIO_OK);
    }
    voice_id = UINT64_C(777);
    assert(dak_game_audio_play(&fixture.engine, &clip, &play, &voice_id) ==
           DAK_GAME_AUDIO_QUEUE_FULL);
    assert(voice_id == UINT64_C(777));
    assert(dak_game_audio_shutdown(&fixture.engine) == DAK_GAME_AUDIO_OK);
}

static void test_invalid_clip_and_nonfinite_controls_fail_closed(void) {
    AudioFixture fixture;
    static const float samples[] = {0.5f, 0.5f};
    DakGameAudioClip clip = {samples, 2U, 96000U, 1U, 0U, 0U, 0U, 0U};
    DakGameAudioPlayParams play = default_play();
    uint64_t voice_id = 0U;
    fixture_init(&fixture, DAK_GAME_AUDIO_PROFILE_NATIVE_STUDIO_96K,
                 96000U, 2U, 0);
    clip.sample_rate_hz = 0U;
    assert(dak_game_audio_play(&fixture.engine, &clip, &play, &voice_id) ==
           DAK_GAME_AUDIO_INVALID_ARGUMENT);
    clip.sample_rate_hz = 96000U;
    play.gain = NAN;
    assert(dak_game_audio_play(&fixture.engine, &clip, &play, &voice_id) ==
           DAK_GAME_AUDIO_INVALID_ARGUMENT);
    assert(dak_game_audio_render_f32(&fixture.engine, NULL, 32U) ==
           DAK_GAME_AUDIO_INVALID_ARGUMENT);
    assert(dak_game_audio_shutdown(&fixture.engine) == DAK_GAME_AUDIO_OK);
}

int main(void) {
    test_platform_profiles_are_explicit_and_bounded();
    test_init_rejects_device_profile_mismatch_and_bad_limits();
    test_music_and_sfx_render_through_voice_mixer();
    test_looping_clip_and_block_budget();
    test_effect_memory_and_parameters_are_checked();
    test_queue_capacity_is_bounded_without_losing_sequence();
    test_invalid_clip_and_nonfinite_controls_fail_closed();
    puts("DAK_GAME_AUDIO_V1:PASS");
    return 0;
}

