#ifndef VENTUSAMPLE_SOUND_TRUTH_H
#define VENTUSAMPLE_SOUND_TRUTH_H

#include "dsp.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_SOUND_DUTY_COUNT 20u
#define PL_SOUND_MAX_ALIGNMENT_SAMPLES 256

typedef enum {
    PL_SOUND_PURPOSE_SAMPLE = 1,
    PL_SOUND_PURPOSE_LOOP = 2,
    PL_SOUND_PURPOSE_DRUM = 3,
    PL_SOUND_PURPOSE_BASS = 4,
    PL_SOUND_PURPOSE_VOCAL = 5,
    PL_SOUND_PURPOSE_AMBIENCE = 6
} pl_sound_purpose;

typedef enum {
    PL_SOUND_DUTY_DIRECT_PURPOSE = 0,
    PL_SOUND_DUTY_LINEAR_ROLE,
    PL_SOUND_DUTY_UPRIGHT_TASK,
    PL_SOUND_DUTY_HONEST_DUTY,
    PL_SOUND_DUTY_FRANK_RESPONSIBILITY,
    PL_SOUND_DUTY_TRUTHFUL_OPERATION,
    PL_SOUND_DUTY_SINCERE_ACTIVITY,
    PL_SOUND_DUTY_GENUINE_PROCESS,
    PL_SOUND_DUTY_AUTHENTIC_OBJECTIVE,
    PL_SOUND_DUTY_UNCURVED_GOAL,
    PL_SOUND_DUTY_LEVEL_ASSIGNMENT,
    PL_SOUND_DUTY_ALIGNED_UTILITY,
    PL_SOUND_DUTY_EVEN_USE,
    PL_SOUND_DUTY_ORDERED_CAPABILITY,
    PL_SOUND_DUTY_CONVENTIONAL_PERFORMANCE,
    PL_SOUND_DUTY_TRADITIONAL_PROCEDURE,
    PL_SOUND_DUTY_UNCOMPLICATED_MODE,
    PL_SOUND_DUTY_PLAIN_MECHANISM,
    PL_SOUND_DUTY_UNAMBIGUOUS_APPLICATION,
    PL_SOUND_DUTY_UNWAVERING_SCOPE
} pl_sound_duty;

typedef enum {
    PL_SOUND_STEP_SINC_RESAMPLE = 0,
    PL_SOUND_STEP_LINEAR_GAIN,
    PL_SOUND_STEP_DC_BLOCK,
    PL_SOUND_STEP_STEREO_LEVELS,
    PL_SOUND_STEP_STEREO_ALIGNMENT,
    PL_SOUND_STEP_RESONANT_LOWPASS,
    PL_SOUND_STEP_VOCAL_BASIC,
    PL_SOUND_STEP_WAVEFORM_FADE,
    PL_SOUND_STEP_EQUAL_POWER_MIX,
    PL_SOUND_STEP_OUTPUT_CEILING
} pl_sound_step;

typedef struct {
    pl_sound_purpose purpose;
    unsigned target_sample_rate; /* zero preserves the source rate */
    double gain_db;
    double dc_cutoff_hz;         /* zero disables the DC blocker */
    double left_gain_db;
    double right_gain_db;
    int left_alignment_samples;
    int right_alignment_samples;
    double lowpass_hz;           /* zero disables the resonant low-pass */
    double resonance_q;
    double vocal_threshold_db;
    double vocal_ratio;
    size_t fade_in_frames;
    size_t fade_out_frames;
    double wet_percent;
    double peak_ceiling_dbfs;
} pl_sound_profile;

typedef struct {
    pl_sound_purpose purpose;
    size_t steps_processed;
    pl_audio_stats input;
    pl_audio_stats output;
} pl_sound_report;

const char *pl_sound_duty_name(pl_sound_duty duty);
const char *pl_sound_duty_api(pl_sound_duty duty);
int pl_sound_purpose_valid(pl_sound_purpose purpose);
const char *pl_sound_purpose_name(pl_sound_purpose purpose);
void pl_sound_profile_defaults(pl_sound_profile *profile,
                               pl_sound_purpose purpose);

int pl_sound_validate_buffer(const pl_audio_buffer *audio);
int pl_sound_measure_honest(const pl_audio_buffer *audio,
                            pl_audio_stats *stats);
int pl_sound_apply_linear_gain(pl_audio_buffer *audio, double gain_db);
int pl_sound_remove_dc(pl_audio_buffer *audio, double cutoff_hz);
int pl_sound_apply_peak_ceiling(pl_audio_buffer *audio, double ceiling_dbfs);
int pl_sound_resample_sinc(const pl_audio_buffer *input,
                           unsigned target_sample_rate,
                           pl_audio_buffer *output);
int pl_sound_load_pcm16_wav(const char *path, pl_audio_buffer *output);
int pl_sound_write_pcm16_wav(const char *path, const pl_audio_buffer *audio);
int pl_sound_bypass_copy(const pl_audio_buffer *input, pl_audio_buffer *output);
int pl_sound_apply_stereo_levels(pl_audio_buffer *audio,
                                 double left_gain_db,
                                 double right_gain_db);
int pl_sound_align_stereo(pl_audio_buffer *audio,
                          int left_alignment_samples,
                          int right_alignment_samples);
int pl_sound_mix_equal_power(const pl_audio_buffer *dry,
                             const pl_audio_buffer *wet,
                             double wet_percent,
                             pl_audio_buffer *output);
int pl_sound_apply_resonant_lowpass(pl_audio_buffer *audio,
                                    double cutoff_hz,
                                    double resonance_q);
int pl_sound_generate_tone(pl_audio_buffer *output,
                           unsigned sample_rate,
                           unsigned channels,
                           double frequency_hz,
                           double seconds,
                           double amplitude);
int pl_sound_apply_vocal_basic(pl_audio_buffer *audio,
                               double highpass_hz,
                               double threshold_db,
                               double ratio);
int pl_sound_audition_ab(const pl_audio_buffer *reference_a,
                         const pl_audio_buffer *processed_b,
                         int select_b,
                         pl_audio_buffer *output);
int pl_sound_apply_fade(pl_audio_buffer *audio,
                        size_t fade_in_frames,
                        size_t fade_out_frames);
int pl_sound_finalize_output(pl_audio_buffer *audio,
                             double ceiling_dbfs,
                             pl_audio_stats *stats);

int pl_sound_process_ordered_chain(pl_audio_buffer *audio,
                                   const pl_sound_profile *profile,
                                   const pl_sound_step *steps,
                                   size_t step_count,
                                   pl_sound_report *report);
int pl_sound_process_offline(pl_audio_buffer *audio,
                             const pl_sound_profile *profile,
                             pl_sound_report *report);

#ifdef __cplusplus
}
#endif

#endif
