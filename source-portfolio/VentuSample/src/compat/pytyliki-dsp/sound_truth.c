#include "sound_truth.h"

#include "resample.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PL_SOUND_PI 3.14159265358979323846
#define PL_SOUND_MIN_RATE 8000u
#define PL_SOUND_MAX_RATE 192000u
#define PL_SOUND_STEP_COUNT 10u

static const char *const duty_names[PL_SOUND_DUTY_COUNT] = {
    "Sound Direct Purpose",
    "Sonic Linear Role",
    "Acoustic Upright Task",
    "Auditory Honest Duty",
    "Aural Frank Responsibility",
    "Audio Signal Truthful Operation",
    "Soundwave Sincere Activity",
    "Soundtrack Genuine Process",
    "Recording Authentic Objective",
    "Playback Uncurved Goal",
    "Stereophonic Level Assignment",
    "Phonic Aligned Utility",
    "Acoustics Even Use",
    "Soundscape Ordered Capability",
    "Resonance Conventional Performance",
    "Tone Traditional Procedure",
    "Vocal Uncomplicated Operation Mode",
    "Audition Plain Mechanism",
    "Waveform Unambiguous Application",
    "Audio Output Unwavering Activity Scope"
};

static const char *const duty_apis[PL_SOUND_DUTY_COUNT] = {
    "pl_sound_purpose_name",
    "pl_sound_apply_linear_gain",
    "pl_sound_remove_dc",
    "pl_sound_measure_honest",
    "pl_sound_validate_buffer",
    "pl_sound_apply_peak_ceiling",
    "pl_sound_resample_sinc",
    "pl_sound_process_offline",
    "pl_sound_load_pcm16_wav / pl_sound_write_pcm16_wav",
    "pl_sound_bypass_copy",
    "pl_sound_apply_stereo_levels",
    "pl_sound_align_stereo",
    "pl_sound_mix_equal_power",
    "pl_sound_process_ordered_chain",
    "pl_sound_apply_resonant_lowpass",
    "pl_sound_generate_tone",
    "pl_sound_apply_vocal_basic",
    "pl_sound_audition_ab",
    "pl_sound_apply_fade",
    "pl_sound_finalize_output"
};

static int audio_is_empty(const pl_audio_buffer *audio) {
    return audio != NULL && audio->samples == NULL && audio->frames == 0u &&
           audio->sample_rate == 0u && audio->channels == 0u;
}

static size_t audio_sample_count(const pl_audio_buffer *audio) {
    return audio->frames * (size_t)audio->channels;
}

static int audio_copy(const pl_audio_buffer *source, pl_audio_buffer *output) {
    size_t count;
    float *samples;

    if (pl_sound_validate_buffer(source) != 0 || !audio_is_empty(output)) {
        return -1;
    }

    count = audio_sample_count(source);
    if (count > SIZE_MAX / sizeof(*samples)) {
        return -1;
    }

    samples = (float *)malloc(count * sizeof(*samples));
    if (samples == NULL) {
        return -2;
    }

    memcpy(samples, source->samples, count * sizeof(*samples));
    output->samples = samples;
    output->frames = source->frames;
    output->sample_rate = source->sample_rate;
    output->channels = source->channels;
    return 0;
}

static void audio_replace(pl_audio_buffer *destination, pl_audio_buffer *source) {
    pl_audio_free(destination);
    *destination = *source;
    memset(source, 0, sizeof(*source));
}

static int gain_in_place(pl_audio_buffer *audio, double gain_db) {
    const double gain = pow(10.0, gain_db / 20.0);
    const size_t count = audio_sample_count(audio);

    if (!isfinite(gain) || gain <= 0.0) {
        return -1;
    }

    for (size_t index = 0u; index < count; ++index) {
        const double value = (double)audio->samples[index] * gain;
        if (!isfinite(value) || fabs(value) > (double)FLT_MAX) {
            return -1;
        }
    }

    for (size_t index = 0u; index < count; ++index) {
        audio->samples[index] = (float)((double)audio->samples[index] * gain);
    }
    return 0;
}

static int remove_dc_in_place(pl_audio_buffer *audio, double cutoff_hz) {
    const double alpha = exp(
        -2.0 * PL_SOUND_PI * cutoff_hz / (double)audio->sample_rate
    );

    if (!isfinite(alpha) || alpha <= 0.0 || alpha >= 1.0) {
        return -1;
    }

    for (unsigned channel = 0u; channel < audio->channels; ++channel) {
        double previous_input = 0.0;
        double previous_output = 0.0;

        for (size_t frame = 0u; frame < audio->frames; ++frame) {
            const size_t index = frame * audio->channels + channel;
            const double input = (double)audio->samples[index];
            const double output = alpha * (previous_output + input - previous_input);

            if (!isfinite(output) || fabs(output) > (double)FLT_MAX) {
                return -1;
            }
            audio->samples[index] = (float)output;
            previous_input = input;
            previous_output = output;
        }
    }
    return 0;
}

static int peak_ceiling_in_place(pl_audio_buffer *audio, double ceiling_dbfs) {
    const double ceiling = pow(10.0, ceiling_dbfs / 20.0);
    const size_t count = audio_sample_count(audio);

    if (!isfinite(ceiling) || ceiling <= 0.0 || ceiling > 1.0) {
        return -1;
    }

    for (size_t index = 0u; index < count; ++index) {
        double value = (double)audio->samples[index];
        if (value > ceiling) value = ceiling;
        if (value < -ceiling) value = -ceiling;
        audio->samples[index] = (float)value;
    }
    return 0;
}

static int stereo_levels_in_place(pl_audio_buffer *audio,
                                  double left_gain_db,
                                  double right_gain_db) {
    double left_gain;
    double right_gain;

    if (audio->channels != 2u) {
        return -1;
    }
    left_gain = pow(10.0, left_gain_db / 20.0);
    right_gain = pow(10.0, right_gain_db / 20.0);
    if (!isfinite(left_gain) || !isfinite(right_gain)) {
        return -1;
    }

    for (size_t frame = 0u; frame < audio->frames; ++frame) {
        const double left = (double)audio->samples[frame * 2u] * left_gain;
        const double right = (double)audio->samples[frame * 2u + 1u] * right_gain;
        if (!isfinite(left) || !isfinite(right) ||
            fabs(left) > (double)FLT_MAX || fabs(right) > (double)FLT_MAX) {
            return -1;
        }
    }

    for (size_t frame = 0u; frame < audio->frames; ++frame) {
        audio->samples[frame * 2u] =
            (float)((double)audio->samples[frame * 2u] * left_gain);
        audio->samples[frame * 2u + 1u] =
            (float)((double)audio->samples[frame * 2u + 1u] * right_gain);
    }
    return 0;
}

static int stereo_alignment_in_place(pl_audio_buffer *audio,
                                     int left_alignment_samples,
                                     int right_alignment_samples) {
    size_t count;
    float *aligned;

    if (audio->channels != 2u ||
        left_alignment_samples < -PL_SOUND_MAX_ALIGNMENT_SAMPLES ||
        left_alignment_samples > PL_SOUND_MAX_ALIGNMENT_SAMPLES ||
        right_alignment_samples < -PL_SOUND_MAX_ALIGNMENT_SAMPLES ||
        right_alignment_samples > PL_SOUND_MAX_ALIGNMENT_SAMPLES) {
        return -1;
    }

    count = audio_sample_count(audio);
    if (count > SIZE_MAX / sizeof(*aligned)) {
        return -1;
    }
    aligned = (float *)calloc(count, sizeof(*aligned));
    if (aligned == NULL) {
        return -2;
    }

    for (size_t frame = 0u; frame < audio->frames; ++frame) {
        const long long left_source =
            (long long)frame - (long long)left_alignment_samples;
        const long long right_source =
            (long long)frame - (long long)right_alignment_samples;

        if (left_source >= 0LL && (unsigned long long)left_source <
            (unsigned long long)audio->frames) {
            aligned[frame * 2u] = audio->samples[(size_t)left_source * 2u];
        }
        if (right_source >= 0LL && (unsigned long long)right_source <
            (unsigned long long)audio->frames) {
            aligned[frame * 2u + 1u] =
                audio->samples[(size_t)right_source * 2u + 1u];
        }
    }

    memcpy(audio->samples, aligned, count * sizeof(*aligned));
    free(aligned);
    return 0;
}

static int resonant_lowpass_in_place(pl_audio_buffer *audio,
                                     double cutoff_hz,
                                     double resonance_q) {
    const double omega = 2.0 * PL_SOUND_PI * cutoff_hz / (double)audio->sample_rate;
    const double cosine = cos(omega);
    const double sine = sin(omega);
    const double alpha = sine / (2.0 * resonance_q);
    const double a0 = 1.0 + alpha;
    const double b0 = ((1.0 - cosine) * 0.5) / a0;
    const double b1 = (1.0 - cosine) / a0;
    const double b2 = b0;
    const double a1 = (-2.0 * cosine) / a0;
    const double a2 = (1.0 - alpha) / a0;

    if (!isfinite(b0) || !isfinite(b1) || !isfinite(b2) ||
        !isfinite(a1) || !isfinite(a2) || a0 <= 0.0) {
        return -1;
    }

    for (unsigned channel = 0u; channel < audio->channels; ++channel) {
        double state_1 = 0.0;
        double state_2 = 0.0;

        for (size_t frame = 0u; frame < audio->frames; ++frame) {
            const size_t index = frame * audio->channels + channel;
            const double input = (double)audio->samples[index];
            const double output = b0 * input + state_1;
            const double next_1 = b1 * input - a1 * output + state_2;
            const double next_2 = b2 * input - a2 * output;

            if (!isfinite(output) || !isfinite(next_1) || !isfinite(next_2) ||
                fabs(output) > (double)FLT_MAX) {
                return -1;
            }
            audio->samples[index] = (float)output;
            state_1 = next_1;
            state_2 = next_2;
        }
    }
    return 0;
}

static int vocal_basic_in_place(pl_audio_buffer *audio,
                                double highpass_hz,
                                double threshold_db,
                                double ratio) {
    double threshold;
    size_t count;

    if (remove_dc_in_place(audio, highpass_hz) != 0) {
        return -1;
    }

    threshold = pow(10.0, threshold_db / 20.0);
    if (!isfinite(threshold) || threshold <= 0.0 || threshold > 1.0) {
        return -1;
    }

    count = audio_sample_count(audio);
    for (size_t index = 0u; index < count; ++index) {
        const double input = (double)audio->samples[index];
        const double magnitude = fabs(input);
        double output = input;

        if (magnitude > threshold) {
            const double compressed = threshold *
                pow(magnitude / threshold, 1.0 / ratio);
            output = copysign(compressed, input);
        }
        if (!isfinite(output) || fabs(output) > (double)FLT_MAX) {
            return -1;
        }
        audio->samples[index] = (float)output;
    }
    return 0;
}

static int fade_in_place(pl_audio_buffer *audio,
                         size_t fade_in_frames,
                         size_t fade_out_frames) {
    if (fade_in_frames > audio->frames || fade_out_frames > audio->frames ||
        fade_in_frames > audio->frames - fade_out_frames) {
        return -1;
    }

    for (size_t frame = 0u; frame < audio->frames; ++frame) {
        double gain = 1.0;
        if (fade_in_frames > 0u && frame < fade_in_frames) {
            gain *= fade_in_frames == 1u
                ? 0.0
                : (double)frame / (double)(fade_in_frames - 1u);
        }
        if (fade_out_frames > 0u && frame >= audio->frames - fade_out_frames) {
            gain *= fade_out_frames == 1u
                ? 0.0
                : (double)(audio->frames - 1u - frame) /
                    (double)(fade_out_frames - 1u);
        }
        for (unsigned channel = 0u; channel < audio->channels; ++channel) {
            const size_t index = frame * audio->channels + channel;
            const double output = (double)audio->samples[index] * gain;
            if (!isfinite(output) || fabs(output) > (double)FLT_MAX) {
                return -1;
            }
            audio->samples[index] = (float)output;
        }
    }
    return 0;
}

static int profile_valid(const pl_audio_buffer *audio,
                         const pl_sound_profile *profile) {
    unsigned effective_rate;
    size_t effective_frames;

    if (pl_sound_validate_buffer(audio) != 0 || profile == NULL ||
        !pl_sound_purpose_valid(profile->purpose)) {
        return 0;
    }
    if (profile->target_sample_rate != 0u &&
        (profile->target_sample_rate < PL_SOUND_MIN_RATE ||
         profile->target_sample_rate > PL_SOUND_MAX_RATE)) {
        return 0;
    }
    effective_rate = profile->target_sample_rate != 0u
        ? profile->target_sample_rate : audio->sample_rate;
    if (effective_rate == audio->sample_rate) {
        effective_frames = audio->frames;
    } else {
        const double ratio = (double)effective_rate / (double)audio->sample_rate;
        const double rounded_frames =
            floor((double)audio->frames * ratio + 0.5);
        if (!isfinite(rounded_frames) || rounded_frames < 1.0 ||
            rounded_frames > (double)PL_AUDIO_MAX_FRAMES) {
            return 0;
        }
        effective_frames = (size_t)rounded_frames;
    }
    if (!isfinite(profile->gain_db) ||
        profile->gain_db < -60.0 || profile->gain_db > 24.0 ||
        !isfinite(profile->dc_cutoff_hz) ||
        profile->dc_cutoff_hz < 0.0 || profile->dc_cutoff_hz > 60.0 ||
        (profile->dc_cutoff_hz > 0.0 &&
         profile->dc_cutoff_hz >= (double)effective_rate * 0.1) ||
        !isfinite(profile->left_gain_db) ||
        !isfinite(profile->right_gain_db) ||
        profile->left_gain_db < -24.0 || profile->left_gain_db > 24.0 ||
        profile->right_gain_db < -24.0 || profile->right_gain_db > 24.0 ||
        !isfinite(profile->wet_percent) ||
        profile->wet_percent < 0.0 || profile->wet_percent > 100.0 ||
        !isfinite(profile->lowpass_hz) || profile->lowpass_hz < 0.0 ||
        (profile->lowpass_hz > 0.0 &&
         (profile->lowpass_hz < 10.0 ||
          profile->lowpass_hz >= (double)effective_rate * 0.49)) ||
        !isfinite(profile->resonance_q) ||
        profile->resonance_q < 0.5 || profile->resonance_q > 20.0 ||
        !isfinite(profile->vocal_threshold_db) ||
        profile->vocal_threshold_db < -36.0 ||
        profile->vocal_threshold_db > -3.0 ||
        !isfinite(profile->vocal_ratio) ||
        profile->vocal_ratio < 1.0 || profile->vocal_ratio > 6.0 ||
        !isfinite(profile->peak_ceiling_dbfs) ||
        profile->peak_ceiling_dbfs < -24.0 ||
        profile->peak_ceiling_dbfs > 0.0 ||
        profile->fade_in_frames > audio->frames ||
        profile->fade_out_frames > audio->frames ||
        profile->fade_in_frames > audio->frames - profile->fade_out_frames ||
        profile->left_alignment_samples < -PL_SOUND_MAX_ALIGNMENT_SAMPLES ||
        profile->left_alignment_samples > PL_SOUND_MAX_ALIGNMENT_SAMPLES ||
        profile->right_alignment_samples < -PL_SOUND_MAX_ALIGNMENT_SAMPLES ||
        profile->right_alignment_samples > PL_SOUND_MAX_ALIGNMENT_SAMPLES) {
        return 0;
    }
    if (audio->channels != 2u &&
        (profile->left_gain_db != 0.0 || profile->right_gain_db != 0.0 ||
         profile->left_alignment_samples != 0 ||
         profile->right_alignment_samples != 0)) {
        return 0;
    }
    return 1;
}

static int step_known(pl_sound_step step) {
    return step >= PL_SOUND_STEP_SINC_RESAMPLE &&
        step <= PL_SOUND_STEP_OUTPUT_CEILING;
}

const char *pl_sound_duty_name(pl_sound_duty duty) {
    if ((unsigned)duty >= PL_SOUND_DUTY_COUNT) {
        return NULL;
    }
    return duty_names[(unsigned)duty];
}

const char *pl_sound_duty_api(pl_sound_duty duty) {
    if ((unsigned)duty >= PL_SOUND_DUTY_COUNT) {
        return NULL;
    }
    return duty_apis[(unsigned)duty];
}

int pl_sound_purpose_valid(pl_sound_purpose purpose) {
    return purpose >= PL_SOUND_PURPOSE_SAMPLE &&
        purpose <= PL_SOUND_PURPOSE_AMBIENCE;
}

const char *pl_sound_purpose_name(pl_sound_purpose purpose) {
    switch (purpose) {
        case PL_SOUND_PURPOSE_SAMPLE: return "sample";
        case PL_SOUND_PURPOSE_LOOP: return "loop";
        case PL_SOUND_PURPOSE_DRUM: return "drum";
        case PL_SOUND_PURPOSE_BASS: return "bass";
        case PL_SOUND_PURPOSE_VOCAL: return "vocal";
        case PL_SOUND_PURPOSE_AMBIENCE: return "ambience";
        default: return NULL;
    }
}

void pl_sound_profile_defaults(pl_sound_profile *profile,
                               pl_sound_purpose purpose) {
    if (profile == NULL) {
        return;
    }
    memset(profile, 0, sizeof(*profile));
    profile->purpose = pl_sound_purpose_valid(purpose)
        ? purpose : PL_SOUND_PURPOSE_SAMPLE;
    profile->wet_percent = 100.0;
    profile->resonance_q = 0.707;
    profile->vocal_threshold_db = -18.0;
    profile->vocal_ratio = 2.5;
    profile->peak_ceiling_dbfs = -0.3;
}

int pl_sound_validate_buffer(const pl_audio_buffer *audio) {
    size_t count;

    if (audio == NULL || audio->samples == NULL || audio->frames == 0u ||
        audio->frames > (size_t)PL_AUDIO_MAX_FRAMES ||
        (audio->channels != 1u && audio->channels != 2u) ||
        audio->sample_rate < PL_SOUND_MIN_RATE ||
        audio->sample_rate > PL_SOUND_MAX_RATE) {
        return -1;
    }

    count = audio_sample_count(audio);
    for (size_t index = 0u; index < count; ++index) {
        if (!isfinite((double)audio->samples[index])) {
            return -1;
        }
    }
    return 0;
}

int pl_sound_measure_honest(const pl_audio_buffer *audio,
                            pl_audio_stats *stats) {
    if (pl_sound_validate_buffer(audio) != 0 || stats == NULL) {
        return -1;
    }
    return pl_audio_measure(audio, stats);
}

int pl_sound_apply_linear_gain(pl_audio_buffer *audio, double gain_db) {
    pl_audio_buffer working = {0};
    int status;

    if (pl_sound_validate_buffer(audio) != 0 ||
        !isfinite(gain_db) || gain_db < -60.0 || gain_db > 24.0) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = gain_in_place(&working, gain_db);
    if (status == 0) audio_replace(audio, &working);
    pl_audio_free(&working);
    return status;
}

int pl_sound_remove_dc(pl_audio_buffer *audio, double cutoff_hz) {
    pl_audio_buffer working = {0};
    int status;

    if (pl_sound_validate_buffer(audio) != 0 ||
        !isfinite(cutoff_hz) || cutoff_hz < 1.0 || cutoff_hz > 60.0 ||
        cutoff_hz >= (double)audio->sample_rate * 0.1) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = remove_dc_in_place(&working, cutoff_hz);
    if (status == 0) audio_replace(audio, &working);
    pl_audio_free(&working);
    return status;
}

int pl_sound_apply_peak_ceiling(pl_audio_buffer *audio, double ceiling_dbfs) {
    pl_audio_buffer working = {0};
    int status;

    if (pl_sound_validate_buffer(audio) != 0 ||
        !isfinite(ceiling_dbfs) || ceiling_dbfs < -24.0 || ceiling_dbfs > 0.0) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = peak_ceiling_in_place(&working, ceiling_dbfs);
    if (status == 0) audio_replace(audio, &working);
    pl_audio_free(&working);
    return status;
}

int pl_sound_resample_sinc(const pl_audio_buffer *input,
                           unsigned target_sample_rate,
                           pl_audio_buffer *output) {
    if (pl_sound_validate_buffer(input) != 0 || !audio_is_empty(output) ||
        target_sample_rate < PL_SOUND_MIN_RATE ||
        target_sample_rate > PL_SOUND_MAX_RATE) {
        return -1;
    }
    return ventu_audio_resample_sinc(input, target_sample_rate, output);
}

int pl_sound_load_pcm16_wav(const char *path, pl_audio_buffer *output) {
    int status;

    if (path == NULL || !audio_is_empty(output)) {
        return -1;
    }
    status = pl_audio_load_wav(path, output);
    if (status != 0) return status;
    if (pl_sound_validate_buffer(output) != 0) {
        pl_audio_free(output);
        return -1;
    }
    return 0;
}

int pl_sound_write_pcm16_wav(const char *path, const pl_audio_buffer *audio) {
    if (path == NULL || pl_sound_validate_buffer(audio) != 0) {
        return -1;
    }
    return pl_audio_write_wav(path, audio);
}

int pl_sound_bypass_copy(const pl_audio_buffer *input, pl_audio_buffer *output) {
    if (input == output) {
        return -1;
    }
    return audio_copy(input, output);
}

int pl_sound_apply_stereo_levels(pl_audio_buffer *audio,
                                 double left_gain_db,
                                 double right_gain_db) {
    pl_audio_buffer working = {0};
    int status;

    if (pl_sound_validate_buffer(audio) != 0 || audio->channels != 2u ||
        !isfinite(left_gain_db) || !isfinite(right_gain_db) ||
        left_gain_db < -24.0 || left_gain_db > 24.0 ||
        right_gain_db < -24.0 || right_gain_db > 24.0) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = stereo_levels_in_place(&working, left_gain_db, right_gain_db);
    if (status == 0) audio_replace(audio, &working);
    pl_audio_free(&working);
    return status;
}

int pl_sound_align_stereo(pl_audio_buffer *audio,
                          int left_alignment_samples,
                          int right_alignment_samples) {
    pl_audio_buffer working = {0};
    int status;

    if (pl_sound_validate_buffer(audio) != 0 || audio->channels != 2u) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = stereo_alignment_in_place(
        &working, left_alignment_samples, right_alignment_samples
    );
    if (status == 0) audio_replace(audio, &working);
    pl_audio_free(&working);
    return status;
}

int pl_sound_mix_equal_power(const pl_audio_buffer *dry,
                             const pl_audio_buffer *wet,
                             double wet_percent,
                             pl_audio_buffer *output) {
    pl_audio_buffer mixed = {0};
    double dry_gain;
    double wet_gain;
    size_t count;

    if (pl_sound_validate_buffer(dry) != 0 ||
        pl_sound_validate_buffer(wet) != 0 ||
        !audio_is_empty(output) || wet_percent < 0.0 ||
        wet_percent > 100.0 || !isfinite(wet_percent) ||
        dry->frames != wet->frames ||
        dry->sample_rate != wet->sample_rate ||
        dry->channels != wet->channels) {
        return -1;
    }

    count = audio_sample_count(dry);
    if (count > SIZE_MAX / sizeof(*mixed.samples)) return -1;
    mixed.samples = (float *)malloc(count * sizeof(*mixed.samples));
    if (mixed.samples == NULL) return -2;
    mixed.frames = dry->frames;
    mixed.sample_rate = dry->sample_rate;
    mixed.channels = dry->channels;

    if (wet_percent == 0.0) {
        memcpy(mixed.samples, dry->samples, count * sizeof(*mixed.samples));
    } else if (wet_percent == 100.0) {
        memcpy(mixed.samples, wet->samples, count * sizeof(*mixed.samples));
    } else {
        const double angle = wet_percent * PL_SOUND_PI / 200.0;
        dry_gain = cos(angle);
        wet_gain = sin(angle);
        for (size_t index = 0u; index < count; ++index) {
            const double value =
                (double)dry->samples[index] * dry_gain +
                (double)wet->samples[index] * wet_gain;
            if (!isfinite(value) || fabs(value) > (double)FLT_MAX) {
                pl_audio_free(&mixed);
                return -1;
            }
            mixed.samples[index] = (float)value;
        }
    }

    *output = mixed;
    return 0;
}

int pl_sound_apply_resonant_lowpass(pl_audio_buffer *audio,
                                    double cutoff_hz,
                                    double resonance_q) {
    pl_audio_buffer working = {0};
    int status;

    if (pl_sound_validate_buffer(audio) != 0 ||
        !isfinite(cutoff_hz) || cutoff_hz < 10.0 ||
        cutoff_hz >= (double)audio->sample_rate * 0.49 ||
        !isfinite(resonance_q) || resonance_q < 0.5 || resonance_q > 20.0) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = resonant_lowpass_in_place(&working, cutoff_hz, resonance_q);
    if (status == 0) audio_replace(audio, &working);
    pl_audio_free(&working);
    return status;
}

int pl_sound_generate_tone(pl_audio_buffer *output,
                           unsigned sample_rate,
                           unsigned channels,
                           double frequency_hz,
                           double seconds,
                           double amplitude) {
    if (!audio_is_empty(output) || !isfinite(amplitude) ||
        amplitude < 0.0 || amplitude > 1.0) {
        return -1;
    }
    if (pl_audio_generate_tone(
        output, sample_rate, channels, frequency_hz, seconds
    ) != 0) {
        return -1;
    }
    {
        const double scale = amplitude / 0.7;
        const size_t count = audio_sample_count(output);
        for (size_t index = 0u; index < count; ++index) {
            output->samples[index] =
                (float)((double)output->samples[index] * scale);
        }
    }
    return pl_sound_validate_buffer(output);
}

int pl_sound_apply_vocal_basic(pl_audio_buffer *audio,
                               double highpass_hz,
                               double threshold_db,
                               double ratio) {
    pl_audio_buffer working = {0};
    int status;

    if (pl_sound_validate_buffer(audio) != 0 ||
        !isfinite(highpass_hz) || highpass_hz < 40.0 ||
        highpass_hz > 250.0 ||
        highpass_hz >= (double)audio->sample_rate * 0.1 ||
        !isfinite(threshold_db) || threshold_db < -36.0 ||
        threshold_db > -3.0 ||
        !isfinite(ratio) || ratio < 1.0 || ratio > 6.0) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = vocal_basic_in_place(&working, highpass_hz, threshold_db, ratio);
    if (status == 0) audio_replace(audio, &working);
    pl_audio_free(&working);
    return status;
}

int pl_sound_audition_ab(const pl_audio_buffer *reference_a,
                         const pl_audio_buffer *processed_b,
                         int select_b,
                         pl_audio_buffer *output) {
    if (select_b != 0 && select_b != 1) return -1;
    if (pl_sound_validate_buffer(reference_a) != 0 ||
        pl_sound_validate_buffer(processed_b) != 0 ||
        reference_a->frames != processed_b->frames ||
        reference_a->sample_rate != processed_b->sample_rate ||
        reference_a->channels != processed_b->channels) {
        return -1;
    }
    return audio_copy(select_b ? processed_b : reference_a, output);
}

int pl_sound_apply_fade(pl_audio_buffer *audio,
                        size_t fade_in_frames,
                        size_t fade_out_frames) {
    pl_audio_buffer working = {0};
    int status;

    if (pl_sound_validate_buffer(audio) != 0 ||
        fade_in_frames > audio->frames || fade_out_frames > audio->frames ||
        fade_in_frames > audio->frames - fade_out_frames) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = fade_in_place(&working, fade_in_frames, fade_out_frames);
    if (status == 0) audio_replace(audio, &working);
    pl_audio_free(&working);
    return status;
}

int pl_sound_finalize_output(pl_audio_buffer *audio,
                             double ceiling_dbfs,
                             pl_audio_stats *stats) {
    pl_audio_stats measured;

    if (stats == NULL || pl_sound_validate_buffer(audio) != 0 ||
        !isfinite(ceiling_dbfs) || ceiling_dbfs < -24.0 ||
        ceiling_dbfs > 0.0) {
        return -1;
    }
    if (pl_sound_apply_peak_ceiling(audio, ceiling_dbfs) != 0 ||
        pl_sound_measure_honest(audio, &measured) != 0) {
        return -1;
    }
    *stats = measured;
    return 0;
}

int pl_sound_process_ordered_chain(pl_audio_buffer *audio,
                                   const pl_sound_profile *profile,
                                   const pl_sound_step *steps,
                                   size_t step_count,
                                   pl_sound_report *report) {
    pl_audio_buffer working = {0};
    pl_audio_buffer dry = {0};
    pl_audio_stats input_stats;
    pl_audio_stats output_stats;
    unsigned seen_steps = 0u;
    int output_ceiling_seen = 0;
    int transform_seen = 0;
    int status;

    if (!profile_valid(audio, profile) || steps == NULL || report == NULL ||
        step_count == 0u || step_count > PL_SOUND_STEP_COUNT) {
        return -1;
    }

    if (profile->target_sample_rate != 0u &&
        steps[0] != PL_SOUND_STEP_SINC_RESAMPLE) {
        return -1;
    }
    for (size_t index = 0u; index < step_count; ++index) {
        const pl_sound_step step = steps[index];
        unsigned bit;

        if (!step_known(step)) {
            return -1;
        }
        bit = 1u << (unsigned)step;
        if ((seen_steps & bit) != 0u || output_ceiling_seen) {
            return -1;
        }
        if (step == PL_SOUND_STEP_SINC_RESAMPLE && transform_seen) {
            return -1;
        }
        if (step == PL_SOUND_STEP_OUTPUT_CEILING) {
            output_ceiling_seen = 1;
            if (index + 1u != step_count) return -1;
        } else {
            transform_seen = 1;
        }
        seen_steps |= bit;
    }
    if (!output_ceiling_seen) {
        return -1;
    }

    if (pl_sound_measure_honest(audio, &input_stats) != 0) {
        return -1;
    }
    status = audio_copy(audio, &working);
    if (status != 0) return status;
    status = audio_copy(audio, &dry);
    if (status != 0) {
        pl_audio_free(&working);
        return status;
    }

    for (size_t index = 0u; index < step_count; ++index) {
        const pl_sound_step step = steps[index];

        switch (step) {
            case PL_SOUND_STEP_SINC_RESAMPLE:
                if (profile->target_sample_rate != 0u &&
                    profile->target_sample_rate != working.sample_rate) {
                    pl_audio_buffer converted_working = {0};
                    pl_audio_buffer converted_dry = {0};

                    status = pl_sound_resample_sinc(
                        &working, profile->target_sample_rate, &converted_working
                    );
                    if (status == 0) {
                        status = pl_sound_resample_sinc(
                            &dry, profile->target_sample_rate, &converted_dry
                        );
                    }
                    if (status != 0) {
                        pl_audio_free(&converted_working);
                        pl_audio_free(&converted_dry);
                        goto failed;
                    }
                    audio_replace(&working, &converted_working);
                    audio_replace(&dry, &converted_dry);
                }
                break;

            case PL_SOUND_STEP_LINEAR_GAIN:
                status = gain_in_place(&working, profile->gain_db);
                if (status != 0) goto failed;
                break;

            case PL_SOUND_STEP_DC_BLOCK:
                if (profile->dc_cutoff_hz > 0.0) {
                    status = remove_dc_in_place(&working, profile->dc_cutoff_hz);
                    if (status != 0) goto failed;
                }
                break;

            case PL_SOUND_STEP_STEREO_LEVELS:
                if (working.channels == 2u) {
                    status = stereo_levels_in_place(
                        &working, profile->left_gain_db, profile->right_gain_db
                    );
                    if (status != 0) goto failed;
                }
                break;

            case PL_SOUND_STEP_STEREO_ALIGNMENT:
                if (working.channels == 2u) {
                    status = stereo_alignment_in_place(
                        &working,
                        profile->left_alignment_samples,
                        profile->right_alignment_samples
                    );
                    if (status != 0) goto failed;
                }
                break;

            case PL_SOUND_STEP_RESONANT_LOWPASS:
                if (profile->lowpass_hz > 0.0) {
                    status = resonant_lowpass_in_place(
                        &working, profile->lowpass_hz, profile->resonance_q
                    );
                    if (status != 0) goto failed;
                }
                break;

            case PL_SOUND_STEP_VOCAL_BASIC:
                if (profile->purpose != PL_SOUND_PURPOSE_VOCAL) {
                    status = -1;
                    goto failed;
                }
                status = vocal_basic_in_place(
                    &working,
                    90.0,
                    profile->vocal_threshold_db,
                    profile->vocal_ratio
                );
                if (status != 0) goto failed;
                break;

            case PL_SOUND_STEP_WAVEFORM_FADE:
                status = fade_in_place(
                    &working, profile->fade_in_frames, profile->fade_out_frames
                );
                if (status != 0) goto failed;
                break;

            case PL_SOUND_STEP_EQUAL_POWER_MIX: {
                pl_audio_buffer mixed = {0};
                status = pl_sound_mix_equal_power(
                    &dry, &working, profile->wet_percent, &mixed
                );
                if (status != 0) goto failed;
                audio_replace(&working, &mixed);
                break;
            }

            case PL_SOUND_STEP_OUTPUT_CEILING:
                status = peak_ceiling_in_place(
                    &working, profile->peak_ceiling_dbfs
                );
                if (status != 0) goto failed;
                break;
        }
    }

    if (pl_sound_measure_honest(&working, &output_stats) != 0) {
        status = -1;
        goto failed;
    }

    {
        pl_sound_report result;
        result.purpose = profile->purpose;
        result.steps_processed = step_count;
        result.input = input_stats;
        result.output = output_stats;

        pl_audio_free(audio);
        *audio = working;
        memset(&working, 0, sizeof(working));
        pl_audio_free(&dry);
        *report = result;
    }
    return 0;

failed:
    pl_audio_free(&working);
    pl_audio_free(&dry);
    return status;
}

int pl_sound_process_offline(pl_audio_buffer *audio,
                             const pl_sound_profile *profile,
                             pl_sound_report *report) {
    pl_sound_step steps[PL_SOUND_STEP_COUNT];
    size_t count = 0u;

    if (profile == NULL) return -1;

    steps[count++] = PL_SOUND_STEP_SINC_RESAMPLE;
    steps[count++] = PL_SOUND_STEP_LINEAR_GAIN;
    steps[count++] = PL_SOUND_STEP_DC_BLOCK;
    steps[count++] = PL_SOUND_STEP_STEREO_LEVELS;
    steps[count++] = PL_SOUND_STEP_STEREO_ALIGNMENT;
    steps[count++] = PL_SOUND_STEP_RESONANT_LOWPASS;
    if (profile->purpose == PL_SOUND_PURPOSE_VOCAL) {
        steps[count++] = PL_SOUND_STEP_VOCAL_BASIC;
    }
    steps[count++] = PL_SOUND_STEP_WAVEFORM_FADE;
    steps[count++] = PL_SOUND_STEP_EQUAL_POWER_MIX;
    steps[count++] = PL_SOUND_STEP_OUTPUT_CEILING;

    return pl_sound_process_ordered_chain(audio, profile, steps, count, report);
}
