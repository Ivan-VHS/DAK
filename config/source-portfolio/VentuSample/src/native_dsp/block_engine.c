#include "ventu_block_engine.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846

static int valid(const float *values, size_t count) {
    if (values == NULL || count == 0U) return 0;
    for (size_t index = 0U; index < count; ++index) {
        if (!isfinite((double)values[index])) return 0;
    }
    return 1;
}

static int checked_float_bytes(size_t count, size_t *bytes) {
    if (bytes == NULL || count == 0U || count > SIZE_MAX / sizeof(float))
        return 0;
    *bytes = count * sizeof(float);
    return 1;
}

int ventu_dsp_engine_init(ventu_dsp_engine *engine, unsigned sample_rate,
                          unsigned block_frames) {
    if (engine == NULL || sample_rate < 8000U || sample_rate > 384000U ||
        block_frames == 0U || block_frames > 65536U) return -1;
    engine->backend = VENTU_DSP_BACKEND_SCALAR;
    engine->sample_rate = sample_rate;
    engine->max_block_frames = block_frames;
    return 0;
}

const char *ventu_dsp_backend_name(ventu_dsp_backend backend) {
    return backend == VENTU_DSP_BACKEND_SCALAR
        ? "portable-c11-scalar" : "unknown";
}

static int engine_accepts_block(const ventu_dsp_engine *engine, size_t count) {
    return engine != NULL &&
        engine->backend == VENTU_DSP_BACKEND_SCALAR &&
        engine->sample_rate >= 8000U && engine->sample_rate <= 384000U &&
        engine->max_block_frames > 0U && count > 0U &&
        count <= (size_t)engine->max_block_frames;
}

int ventu_dsp_engine_biquad_process(const ventu_dsp_engine *engine,
                                    ventu_dsp_biquad *filter,
                                    const float *input, float *output,
                                    size_t count) {
    if (!engine_accepts_block(engine, count)) return -1;
    return ventu_dsp_biquad_process(filter, input, output, count);
}

int ventu_dsp_engine_fir_process(const ventu_dsp_engine *engine,
                                 ventu_dsp_fir *filter,
                                 const float *input, float *output,
                                 size_t count) {
    if (!engine_accepts_block(engine, count)) return -1;
    return ventu_dsp_fir_process(filter, input, output, count);
}

int ventu_dsp_engine_limiter_process(const ventu_dsp_engine *engine,
                                     ventu_dsp_limiter *limiter,
                                     const float *input, float *output,
                                     size_t count) {
    if (!engine_accepts_block(engine, count)) return -1;
    return ventu_dsp_limiter_process(limiter, input, output, count);
}

int ventu_dsp_biquad_lowpass_init(ventu_dsp_biquad *filter,
                                  unsigned sample_rate, double cutoff_hz,
                                  double q) {
    double omega, cosine, sine, alpha, a0;
    if (filter == NULL || sample_rate < 8000U || sample_rate > 384000U ||
        !isfinite(cutoff_hz) || !isfinite(q) || cutoff_hz <= 0.0 ||
        cutoff_hz >= (double)sample_rate * 0.49 || q < 0.1 || q > 20.0)
        return -1;
    omega = 2.0 * PI * cutoff_hz / (double)sample_rate;
    cosine = cos(omega);
    sine = sin(omega);
    alpha = sine / (2.0 * q);
    a0 = 1.0 + alpha;
    filter->b0 = ((1.0 - cosine) * 0.5) / a0;
    filter->b1 = (1.0 - cosine) / a0;
    filter->b2 = filter->b0;
    filter->a1 = (-2.0 * cosine) / a0;
    filter->a2 = (1.0 - alpha) / a0;
    filter->z1 = 0.0;
    filter->z2 = 0.0;
    return 0;
}

void ventu_dsp_biquad_reset(ventu_dsp_biquad *filter) {
    if (filter != NULL) {
        filter->z1 = 0.0;
        filter->z2 = 0.0;
    }
}

/*
 * These C11 kernels are offline operations. Output is staged so a numerical
 * failure never exposes a partially processed block or partially advanced
 * filter state. Allocation size is checked before every temporary buffer.
 */
int ventu_dsp_biquad_process(ventu_dsp_biquad *filter,
                             const float *input, float *output,
                             size_t count) {
    size_t output_bytes;
    float *staged_output;
    double z1, z2;

    if (filter == NULL || input == NULL || output == NULL || count == 0U)
        return -1;
    if (!checked_float_bytes(count, &output_bytes)) return -3;
    if (!valid(input, count) ||
        !isfinite(filter->b0) || !isfinite(filter->b1) ||
        !isfinite(filter->b2) || !isfinite(filter->a1) ||
        !isfinite(filter->a2) || !isfinite(filter->z1) ||
        !isfinite(filter->z2)) return -1;

    staged_output = (float *)malloc(output_bytes);
    if (staged_output == NULL) return -3;

    z1 = filter->z1;
    z2 = filter->z2;
    for (size_t index = 0U; index < count; ++index) {
        const double sample = (double)input[index];
        const double filtered = filter->b0 * sample + z1;
        const double next_z1 = filter->b1 * sample - filter->a1 * filtered + z2;
        const double next_z2 = filter->b2 * sample - filter->a2 * filtered;
        if (!isfinite(filtered) || !isfinite(next_z1) || !isfinite(next_z2) ||
            fabs(filtered) > FLT_MAX) {
            free(staged_output);
            return -2;
        }
        staged_output[index] = (float)filtered;
        z1 = next_z1;
        z2 = next_z2;
    }

    memcpy(output, staged_output, output_bytes);
    filter->z1 = z1;
    filter->z2 = z2;
    free(staged_output);
    return 0;
}

int ventu_dsp_fir_init(ventu_dsp_fir *filter, const float *coefficients,
                       size_t taps, float *state, size_t state_capacity) {
    if (filter == NULL || coefficients == NULL || state == NULL ||
        taps == 0U || taps > 4096U || state_capacity < taps)
        return -1;
    for (size_t index = 0U; index < taps; ++index) {
        if (!isfinite((double)coefficients[index])) return -1;
    }
    filter->coefficients = coefficients;
    filter->state = state;
    filter->taps = taps;
    filter->cursor = 0U;
    memset(state, 0, taps * sizeof(*state));
    return 0;
}

void ventu_dsp_fir_reset(ventu_dsp_fir *filter) {
    if (filter != NULL && filter->state != NULL &&
        filter->taps > 0U && filter->taps <= 4096U) {
        memset(filter->state, 0, filter->taps * sizeof(*filter->state));
        filter->cursor = 0U;
    }
}

int ventu_dsp_fir_process(ventu_dsp_fir *filter, const float *input,
                          float *output, size_t count) {
    size_t output_bytes;
    size_t state_bytes;
    float *staged_output;
    float *staged_state;
    size_t cursor;

    if (filter == NULL || filter->coefficients == NULL ||
        filter->state == NULL || filter->taps == 0U ||
        filter->taps > 4096U || filter->cursor >= filter->taps ||
        input == NULL || output == NULL || count == 0U) return -1;
    if (!checked_float_bytes(count, &output_bytes) ||
        !checked_float_bytes(filter->taps, &state_bytes)) return -3;
    if (!valid(input, count) || !valid(filter->state, filter->taps)) return -1;
    for (size_t index = 0U; index < filter->taps; ++index) {
        if (!isfinite((double)filter->coefficients[index])) return -1;
    }

    staged_output = (float *)malloc(output_bytes);
    staged_state = (float *)malloc(state_bytes);
    if (staged_output == NULL || staged_state == NULL) {
        free(staged_output);
        free(staged_state);
        return -3;
    }
    memcpy(staged_state, filter->state, state_bytes);
    cursor = filter->cursor;

    for (size_t index = 0U; index < count; ++index) {
        double accumulator = 0.0;
        staged_state[cursor] = input[index];
        for (size_t tap = 0U; tap < filter->taps; ++tap) {
            const size_t position = (cursor + filter->taps - tap) % filter->taps;
            accumulator += (double)filter->coefficients[tap] *
                (double)staged_state[position];
        }
        if (!isfinite(accumulator) || fabs(accumulator) > FLT_MAX) {
            free(staged_output);
            free(staged_state);
            return -2;
        }
        staged_output[index] = (float)accumulator;
        cursor = (cursor + 1U) % filter->taps;
    }

    memcpy(output, staged_output, output_bytes);
    memcpy(filter->state, staged_state, state_bytes);
    filter->cursor = cursor;
    free(staged_output);
    free(staged_state);
    return 0;
}

int ventu_dsp_limiter_init(ventu_dsp_limiter *limiter, unsigned sample_rate,
                           double threshold_db, double attack_ms,
                           double release_ms) {
    if (limiter == NULL || sample_rate < 8000U || sample_rate > 384000U ||
        !isfinite(threshold_db) || !isfinite(attack_ms) ||
        !isfinite(release_ms) || threshold_db < -60.0 ||
        threshold_db > 0.0 || attack_ms < 0.1 || attack_ms > 100.0 ||
        release_ms < 1.0 || release_ms > 2000.0) return -1;
    limiter->threshold = pow(10.0, threshold_db / 20.0);
    limiter->attack_coeff = exp(-1.0 / (0.001 * attack_ms * (double)sample_rate));
    limiter->release_coeff = exp(-1.0 / (0.001 * release_ms * (double)sample_rate));
    limiter->envelope = 0.0;
    return 0;
}

void ventu_dsp_limiter_reset(ventu_dsp_limiter *limiter) {
    if (limiter != NULL) limiter->envelope = 0.0;
}

int ventu_dsp_limiter_process(ventu_dsp_limiter *limiter,
                              const float *input, float *output,
                              size_t count) {
    size_t output_bytes;
    float *staged_output;
    double envelope;

    if (limiter == NULL || input == NULL || output == NULL || count == 0U)
        return -1;
    if (!checked_float_bytes(count, &output_bytes)) return -3;
    if (!valid(input, count) ||
        !isfinite(limiter->threshold) || !isfinite(limiter->attack_coeff) ||
        !isfinite(limiter->release_coeff) || !isfinite(limiter->envelope) ||
        limiter->threshold <= 0.0 || limiter->attack_coeff < 0.0 ||
        limiter->attack_coeff >= 1.0 || limiter->release_coeff < 0.0 ||
        limiter->release_coeff >= 1.0) return -1;

    staged_output = (float *)malloc(output_bytes);
    if (staged_output == NULL) return -3;
    envelope = limiter->envelope;

    for (size_t index = 0U; index < count; ++index) {
        const double level = fabs((double)input[index]);
        const double coefficient = level > envelope
            ? limiter->attack_coeff : limiter->release_coeff;
        double gain;
        double sample;

        envelope = coefficient * envelope + (1.0 - coefficient) * level;
        gain = envelope > limiter->threshold
            ? limiter->threshold / envelope : 1.0;
        if (level > limiter->threshold &&
            gain > limiter->threshold / level)
            gain = limiter->threshold / level;
        sample = (double)input[index] * gain;
        if (!isfinite(envelope) || !isfinite(sample) || fabs(sample) > FLT_MAX) {
            free(staged_output);
            return -2;
        }
        staged_output[index] = (float)sample;
    }

    memcpy(output, staged_output, output_bytes);
    limiter->envelope = envelope;
    free(staged_output);
    return 0;
}

int ventu_dsp_measure_block(const float *samples, size_t count,
                            ventu_dsp_block_stats *stats) {
    size_t valid_count = 0U;
    double sum = 0.0;
    double squared_sum = 0.0;

    if (samples == NULL || count == 0U || stats == NULL) return -1;
    memset(stats, 0, sizeof(*stats));
    for (size_t index = 0U; index < count; ++index) {
        const double value = (double)samples[index];
        const double magnitude = fabs(value);
        if (!isfinite(value)) {
            ++stats->non_finite_samples;
            continue;
        }
        ++valid_count;
        if (magnitude > stats->peak) stats->peak = magnitude;
        sum += value;
        squared_sum += value * value;
    }
    if (valid_count == 0U) return -2;
    stats->dc = sum / (double)valid_count;
    stats->rms = sqrt(squared_sum / (double)valid_count);
    return 0;
}
