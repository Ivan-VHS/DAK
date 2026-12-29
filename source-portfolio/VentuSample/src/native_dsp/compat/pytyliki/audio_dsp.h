#ifndef PYTYLIKI_AUDIO_DSP_H
#define PYTYLIKI_AUDIO_DSP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PYTYLIKI_AUDIO_DSP_ABI_VERSION 1u
#define PYTYLIKI_AUDIO_DSP_MIN_SAMPLE_RATE 8000u
#define PYTYLIKI_AUDIO_DSP_MAX_SAMPLE_RATE 192000u
#define PYTYLIKI_AUDIO_DSP_MAX_CHANNELS 2u
#define PYTYLIKI_AUDIO_DSP_MAX_FRAMES 20000000u

#define PYTYLIKI_AUDIO_LOUDNESS_ABI_VERSION 1u
#define PYTYLIKI_AUDIO_LOUDNESS_V1_SIZE 72u
#define PYTYLIKI_AUDIO_LOUDNESS_SAMPLE_RATE 48000u
#define PYTYLIKI_AUDIO_LOUDNESS_WINDOW_FRAMES 19200u
#define PYTYLIKI_AUDIO_LOUDNESS_SHORT_TERM_FRAMES 144000u
#define PYTYLIKI_AUDIO_LOUDNESS_HOP_FRAMES 4800u
#define PYTYLIKI_AUDIO_LOUDNESS_MAX_BLOCKS 4163u

enum {
    PYTYLIKI_AUDIO_DSP_OK = 0,
    PYTYLIKI_AUDIO_DSP_INVALID_ARGUMENT = -1
};

enum {
    PYTYLIKI_AUDIO_LOUDNESS_OK = 0,
    PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT = -1,
    PYTYLIKI_AUDIO_LOUDNESS_BUFFER_TOO_SMALL = -2
};

typedef struct {
    const float *samples;
    uint64_t frames;
    uint32_t sample_rate;
    uint32_t channels;
} pytyliki_audio_buffer_view_v1;

typedef struct {
    uint64_t frames;
    uint64_t over_full_scale_samples;
    uint32_t sample_rate;
    uint32_t channels;
    double peak;
    double rms;
    double crest_db;
    double left_rms;
    double right_rms;
    double left_dc_offset;
    double right_dc_offset;
    double mid_rms;
    double side_rms;
    double stereo_correlation;
    double low_band_rms;
    double mid_band_rms;
    double high_band_rms;
    int32_t stereo_correlation_valid;
} pytyliki_audio_analysis_v1;

/*
 * Read-only, allocation-free analysis of an interleaved mono/stereo float view.
 * The caller owns the samples and must provide at least frames * channels floats.
 * Frames are limited to 20,000,000 and sample rates to 8,000..192,000 Hz.
 *
 * Band RMS values use first-order analysis splits at 160 Hz and 5 kHz
 * (the upper split is capped below Nyquist). They are descriptive estimates,
 * not phase-linear crossover outputs or a mastering loudness meter.
 *
 * Returns OK on success or INVALID_ARGUMENT for malformed/non-finite input.
 * The output structure is replaced only after the full analysis succeeds.
 */
int32_t pytyliki_audio_analyze_v1(
    const pytyliki_audio_buffer_view_v1 *audio,
    pytyliki_audio_analysis_v1 *analysis
);

/*
 * Bounded EBU R128 loudness report. The v1 implementation accepts only 48 kHz
 * mono/stereo float views and at most 20,000,000 frames. A report uses the
 * BS.1770-5 K-weighting filters, 400 ms momentary, 3 s short-term and
 * 400 ms integrated blocks with 75% overlap and -70 LUFS / -10 LU gating.
 *
 * struct_size and abi_version must be checked by consumers. Invalid windows
 * (short input or digital silence) have a false validity flag and a zero value.
 * The output is replaced only after the full analysis succeeds.
 */
typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t sample_rate;
    uint32_t channels;
    uint64_t frames;
    double momentary_lufs;
    double short_term_lufs;
    double integrated_lufs;
    uint32_t integrated_blocks_total;
    uint32_t integrated_blocks_used;
    uint32_t momentary_valid;
    uint32_t short_term_valid;
    uint32_t integrated_valid;
    uint32_t reserved;
} pytyliki_audio_loudness_v1;

int32_t pytyliki_audio_loudness_analyze_v1(
    const pytyliki_audio_buffer_view_v1 *audio,
    pytyliki_audio_loudness_v1 *report
);

/*
 * Encode a validated report as pytyliki.audio-loudness.v1 JSON.
 * Loudness values are integer milli-LUFS to keep serialization locale-free.
 * capacity includes the trailing NUL; written excludes it. On error, output
 * and written remain unchanged.
 */
int32_t pytyliki_audio_loudness_json_v1(
    const pytyliki_audio_loudness_v1 *report,
    char *output,
    uint64_t capacity,
    uint64_t *written
);

#ifdef __cplusplus
}
#endif

#endif
