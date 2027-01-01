#include "signal_analysis_v1.h"

#include <stddef.h>
#include <math.h>
#include <stddef.h>

#define VENTUSAMPLE_AUDIO_PI 3.14159265358979323846264338327950288
#define VENTUSAMPLE_AUDIO_EPSILON 1.0e-18

static double one_pole_coefficient(double cutoff_hz, double sample_rate) {
    return 1.0 - exp((-2.0 * VENTUSAMPLE_AUDIO_PI * cutoff_hz) / sample_rate);
}

static int finite_sample(double value) {
    return isfinite(value) != 0;
}

int32_t ventusample_audio_analyze_v1(
    const ventusample_audio_buffer_view_v1 *audio,
    ventusample_audio_analysis_v1 *analysis
) {
    ventusample_audio_analysis_v1 result = {0};
    double sum_left = 0.0;
    double sum_right = 0.0;
    double square_left = 0.0;
    double square_right = 0.0;
    double cross_lr = 0.0;
    double square_total = 0.0;
    double square_mid = 0.0;
    double square_side = 0.0;
    double square_low = 0.0;
    double square_mid_band = 0.0;
    double square_high = 0.0;
    double peak = 0.0;
    double low_state[VENTUSAMPLE_AUDIO_DSP_MAX_CHANNELS] = {0.0, 0.0};
    double upper_state[VENTUSAMPLE_AUDIO_DSP_MAX_CHANNELS] = {0.0, 0.0};
    double low_alpha;
    double upper_alpha;
    double high_cutoff;
    uint64_t over_full_scale = 0u;
    uint64_t sample_count;
    uint64_t frame;

    if (audio == NULL || analysis == NULL || audio->samples == NULL
        || audio->frames == 0u || audio->frames > VENTUSAMPLE_AUDIO_DSP_MAX_FRAMES
        || audio->sample_rate < VENTUSAMPLE_AUDIO_DSP_MIN_SAMPLE_RATE
        || audio->sample_rate > VENTUSAMPLE_AUDIO_DSP_MAX_SAMPLE_RATE
        || audio->channels == 0u || audio->channels > VENTUSAMPLE_AUDIO_DSP_MAX_CHANNELS
        || audio->frames > UINT64_MAX / audio->channels) {
        return VENTUSAMPLE_AUDIO_DSP_INVALID_ARGUMENT;
    }

    sample_count = audio->frames * audio->channels;
    high_cutoff = fmin(5000.0, (double)audio->sample_rate * 0.35);
    low_alpha = one_pole_coefficient(fmin(160.0, high_cutoff * 0.35),
                                     (double)audio->sample_rate);
    upper_alpha = one_pole_coefficient(high_cutoff, (double)audio->sample_rate);

    for (frame = 0u; frame < audio->frames; ++frame) {
        const uint64_t offset = frame * audio->channels;
        const double left = (double)audio->samples[offset];
        const double right = audio->channels == 2u
            ? (double)audio->samples[offset + 1u] : 0.0;
        const double values[VENTUSAMPLE_AUDIO_DSP_MAX_CHANNELS] = {left, right};
        double mid;
        double side;
        uint32_t channel;

        if (!finite_sample(left) || (audio->channels == 2u && !finite_sample(right))) {
            return VENTUSAMPLE_AUDIO_DSP_INVALID_ARGUMENT;
        }

        sum_left += left;
        square_left += left * left;
        square_total += left * left;
        if (audio->channels == 2u) {
            sum_right += right;
            square_right += right * right;
            cross_lr += left * right;
            square_total += right * right;
        }

        mid = audio->channels == 2u ? (left + right) * 0.5 : left;
        side = audio->channels == 2u ? (left - right) * 0.5 : 0.0;
        square_mid += mid * mid;
        square_side += side * side;

        for (channel = 0u; channel < audio->channels; ++channel) {
            const double sample = values[channel];
            double low;
            double upper;
            double middle;
            double high;

            if (fabs(sample) > peak) peak = fabs(sample);
            if (fabs(sample) >= 1.0) ++over_full_scale;

            low_state[channel] += low_alpha * (sample - low_state[channel]);
            upper_state[channel] += upper_alpha * (sample - upper_state[channel]);
            low = low_state[channel];
            upper = upper_state[channel];
            middle = upper - low;
            high = sample - upper;
            square_low += low * low;
            square_mid_band += middle * middle;
            square_high += high * high;
        }
    }

    result.frames = audio->frames;
    result.over_full_scale_samples = over_full_scale;
    result.sample_rate = audio->sample_rate;
    result.channels = audio->channels;
    result.peak = peak;
    result.rms = sqrt(square_total / (double)sample_count);
    result.left_rms = sqrt(square_left / (double)audio->frames);
    result.right_rms = audio->channels == 2u
        ? sqrt(square_right / (double)audio->frames) : 0.0;
    result.left_dc_offset = sum_left / (double)audio->frames;
    result.right_dc_offset = audio->channels == 2u
        ? sum_right / (double)audio->frames : 0.0;
    result.mid_rms = sqrt(square_mid / (double)audio->frames);
    result.side_rms = sqrt(square_side / (double)audio->frames);
    result.low_band_rms = sqrt(square_low / (double)sample_count);
    result.mid_band_rms = sqrt(square_mid_band / (double)sample_count);
    result.high_band_rms = sqrt(square_high / (double)sample_count);
    result.crest_db = result.rms > 0.0
        ? 20.0 * log10(result.peak / result.rms) : 0.0;

    if (audio->channels == 2u) {
        const double count = (double)audio->frames;
        const double covariance = cross_lr - (sum_left * sum_right) / count;
        const double variance_left = square_left - (sum_left * sum_left) / count;
        const double variance_right = square_right - (sum_right * sum_right) / count;
        const double denominator = sqrt(fmax(0.0, variance_left)
                                        * fmax(0.0, variance_right));
        if (denominator > VENTUSAMPLE_AUDIO_EPSILON && finite_sample(denominator)) {
            result.stereo_correlation = fmax(-1.0, fmin(1.0, covariance / denominator));
            result.stereo_correlation_valid = 1;
        }
    }

    if (!finite_sample(result.peak) || !finite_sample(result.rms)
        || !finite_sample(result.crest_db) || !finite_sample(result.left_dc_offset)
        || !finite_sample(result.right_dc_offset) || !finite_sample(result.mid_rms)
        || !finite_sample(result.side_rms) || !finite_sample(result.low_band_rms)
        || !finite_sample(result.mid_band_rms) || !finite_sample(result.high_band_rms)
        || !finite_sample(result.stereo_correlation)) {
        return VENTUSAMPLE_AUDIO_DSP_INVALID_ARGUMENT;
    }

    *analysis = result;
    return VENTUSAMPLE_AUDIO_DSP_OK;
}
