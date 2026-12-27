#include "audio_dsp.h"

#include <math.h>
#include <stddef.h>

_Static_assert(sizeof(pytyliki_audio_loudness_v1) == PYTYLIKI_AUDIO_LOUDNESS_V1_SIZE,
               "audio loudness v1 ABI size changed");
_Static_assert(offsetof(pytyliki_audio_loudness_v1, frames) == 16u,
               "audio loudness v1 frames offset changed");
_Static_assert(offsetof(pytyliki_audio_loudness_v1, momentary_lufs) == 24u,
               "audio loudness v1 momentary offset changed");
_Static_assert(offsetof(pytyliki_audio_loudness_v1, integrated_blocks_total) == 48u,
               "audio loudness v1 block-count offset changed");
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846
#define TEST_FRAMES UINT64_C(240000)
#define TEST_CHANNELS 2u

static void require(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAILED: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

static void fill_tone(
    float *samples,
    uint64_t frames,
    uint32_t channels,
    double amplitude,
    double frequency
) {
    uint64_t frame;
    for (frame = 0u; frame < frames; ++frame) {
        const float value = (float)(amplitude * sin(
            2.0 * PI * frequency * (double)frame / 48000.0));
        uint32_t channel;
        for (channel = 0u; channel < channels; ++channel)
            samples[frame * channels + channel] = value;
    }
}

static void test_stereo_calibration_and_json(void) {
    const double amplitude = pow(10.0, -18.0 / 20.0);
    float *samples = (float *)malloc(
        (size_t)(TEST_FRAMES * TEST_CHANNELS) * sizeof(float));
    pytyliki_audio_buffer_view_v1 audio = {
        samples, TEST_FRAMES, 48000u, TEST_CHANNELS
    };
    pytyliki_audio_loudness_v1 report = {0};
    char json[512];
    char untouched[8] = "keep";
    uint64_t written = 0u;
    uint64_t untouched_written = 99u;

    require(samples != NULL, "tone buffer allocation should succeed");
    fill_tone(samples, TEST_FRAMES, TEST_CHANNELS, amplitude, 1000.0);
    require(pytyliki_audio_loudness_analyze_v1(&audio, &report)
                == PYTYLIKI_AUDIO_LOUDNESS_OK,
            "stereo 1 kHz calibration signal should analyze");
    require(report.momentary_valid && report.short_term_valid
                && report.integrated_valid,
            "all EBU windows should be valid for a five-second tone");
    require(fabs(report.momentary_lufs + 18.0) < 0.15,
            "stereo momentary calibration should read -18 LUFS");
    require(fabs(report.short_term_lufs + 18.0) < 0.15,
            "stereo short-term calibration should read -18 LUFS");
    require(fabs(report.integrated_lufs + 18.0) < 0.15,
            "stereo integrated calibration should read -18 LUFS");
    require(report.integrated_blocks_total == 47u
                && report.integrated_blocks_used == 47u,
            "five seconds should yield 47 complete 400 ms blocks at 75% overlap");

    require(pytyliki_audio_loudness_json_v1(
                &report, json, sizeof(json), &written)
                == PYTYLIKI_AUDIO_LOUDNESS_OK,
            "valid loudness report should serialize");
    require(written == (uint64_t)strlen(json)
                && strstr(json, "\"schema\":\"pytyliki.audio-loudness.v1\"") != NULL
                && strstr(json, "\"integrated_valid\":true") != NULL
                && strstr(json, "\"integrated_lufs_milli\":-") != NULL,
            "JSON should carry the versioned milli-LUFS envelope");

    require(pytyliki_audio_loudness_json_v1(
                &report, untouched, 4u, &untouched_written)
                == PYTYLIKI_AUDIO_LOUDNESS_BUFFER_TOO_SMALL,
            "serializer should reject a short caller buffer");
    require(strcmp(untouched, "keep") == 0 && untouched_written == 99u,
            "short-buffer failure must leave caller output unchanged");

    free(samples);
}

static void test_relative_gate(void) {
    const double foreground = pow(10.0, -18.0 / 20.0);
    const double background = pow(10.0, -45.0 / 20.0);
    float *samples = (float *)malloc(
        (size_t)(TEST_FRAMES * TEST_CHANNELS) * sizeof(float));
    pytyliki_audio_buffer_view_v1 audio = {
        samples, TEST_FRAMES, 48000u, TEST_CHANNELS
    };
    pytyliki_audio_loudness_v1 report = {0};
    uint64_t frame;

    require(samples != NULL, "gating fixture allocation should succeed");
    fill_tone(samples, TEST_FRAMES, TEST_CHANNELS, foreground, 1000.0);
    for (frame = 144000u; frame < TEST_FRAMES; ++frame) {
        const float value = (float)(background * sin(
            2.0 * PI * 1000.0 * (double)frame / 48000.0));
        samples[frame * 2u] = value;
        samples[frame * 2u + 1u] = value;
    }

    require(pytyliki_audio_loudness_analyze_v1(&audio, &report)
                == PYTYLIKI_AUDIO_LOUDNESS_OK,
            "programme with a quiet tail should analyze");
    require(report.integrated_valid
                && report.integrated_blocks_used < report.integrated_blocks_total,
            "relative gating should exclude sufficiently quiet blocks");
    require(fabs(report.integrated_lufs + 18.0) < 0.4,
            "integrated loudness should remain dominated by foreground blocks");
    require(report.momentary_valid && fabs(report.momentary_lufs + 45.0) < 0.2,
            "momentary loudness should remain ungated");
    free(samples);
}

static void test_mono_calibration(void) {
    const double amplitude = pow(10.0, -18.0 / 20.0);
    float *samples = (float *)malloc((size_t)TEST_FRAMES * sizeof(float));
    pytyliki_audio_buffer_view_v1 audio = {
        samples, TEST_FRAMES, 48000u, 1u
    };
    pytyliki_audio_loudness_v1 report = {0};

    require(samples != NULL, "mono fixture allocation should succeed");
    fill_tone(samples, TEST_FRAMES, 1u, amplitude, 1000.0);
    require(pytyliki_audio_loudness_analyze_v1(&audio, &report)
                == PYTYLIKI_AUDIO_LOUDNESS_OK,
            "mono calibration signal should analyze");
    require(report.integrated_valid && fabs(report.integrated_lufs + 21.0) < 0.15,
            "mono loudness should be 3 dB below the same stereo calibration signal");
    free(samples);
}

static void test_silence_and_short_input(void) {
    float *samples = (float *)calloc(
        (size_t)(TEST_FRAMES * TEST_CHANNELS), sizeof(float));
    pytyliki_audio_buffer_view_v1 audio = {
        samples, TEST_FRAMES, 48000u, TEST_CHANNELS
    };
    pytyliki_audio_loudness_v1 report = {0};

    require(samples != NULL, "silence fixture allocation should succeed");
    require(pytyliki_audio_loudness_analyze_v1(&audio, &report)
                == PYTYLIKI_AUDIO_LOUDNESS_OK,
            "digital silence should be accepted as a measurement");
    require(!report.momentary_valid && !report.short_term_valid
                && !report.integrated_valid,
            "digital silence should expose invalid windows instead of infinities");
    require(report.integrated_blocks_total == 47u
                && report.integrated_blocks_used == 0u,
            "silent integrated blocks should be counted but rejected by the absolute gate");
    require(report.momentary_lufs == 0.0 && report.short_term_lufs == 0.0
                && report.integrated_lufs == 0.0,
            "invalid silence values should remain finite zero sentinels");

    audio.frames = 10000u;
    fill_tone(samples, audio.frames, TEST_CHANNELS, 0.5, 1000.0);
    require(pytyliki_audio_loudness_analyze_v1(&audio, &report)
                == PYTYLIKI_AUDIO_LOUDNESS_OK,
            "short non-empty input should be accepted");
    require(!report.momentary_valid && !report.short_term_valid
                && !report.integrated_valid && report.integrated_blocks_total == 0u,
            "sub-400 ms input must not publish incomplete loudness windows");
    free(samples);
}

static void test_invalid_input_preserves_report(void) {
    const float samples[] = {0.0f, NAN};
    pytyliki_audio_buffer_view_v1 audio = {samples, 2u, 48000u, 1u};
    pytyliki_audio_loudness_v1 report = {0};

    report.frames = 123u;
    require(pytyliki_audio_loudness_analyze_v1(&audio, &report)
                == PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT,
            "non-finite samples should be rejected");
    require(report.frames == 123u,
            "failed analysis must leave the caller report unchanged");

    audio.sample_rate = 44100u;
    require(pytyliki_audio_loudness_analyze_v1(&audio, &report)
                == PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT,
            "unsupported sample rates must be rejected");
    audio.sample_rate = 48000u;
    audio.channels = 3u;
    require(pytyliki_audio_loudness_analyze_v1(&audio, &report)
                == PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT,
            "more than two channels must be rejected");
}

int main(void) {
    test_stereo_calibration_and_json();
    test_relative_gate();
    test_mono_calibration();
    test_silence_and_short_input();
    test_invalid_input_preserves_report();
    puts("Pytyliki EBU R128 loudness tests passed.");
    return EXIT_SUCCESS;
}
