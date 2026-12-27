#include "ventu_block_engine.h"
#include "ventu_audio.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <float.h>
#include <math.h>
#include <string.h>


static void test_fir_ring_wrap_matches_reference(void) {
    const float coefficients[5] = {0.13f, -0.21f, 0.37f, 0.49f, -0.11f};
    const size_t chunk_sizes[5] = {3u, 7u, 1u, 11u, 15u};
    float input[37];
    float actual[37];
    float expected[37];
    float actual_state[5];
    float expected_state[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    ventu_dsp_fir filter;
    size_t expected_cursor = 0u;
    size_t offset = 0u;
    size_t i;
    size_t chunk;

    for (i = 0u; i < 37u; ++i) {
        input[i] = (float)((int)(i % 9u) - 4) * 0.125f;
    }
    assert(ventu_dsp_fir_init(&filter, coefficients, 5u, actual_state, 5u) == 0);

    for (chunk = 0u; chunk < 5u; ++chunk) {
        const size_t count = chunk_sizes[chunk];
        size_t frame;
        assert(ventu_dsp_fir_process(
            &filter, input + offset, actual + offset, count) == 0);
        for (frame = 0u; frame < count; ++frame) {
            size_t tap;
            double accumulator = 0.0;
            expected_state[expected_cursor] = input[offset + frame];
            for (tap = 0u; tap < 5u; ++tap) {
                const size_t position = (expected_cursor + 5u - tap) % 5u;
                accumulator += (double)coefficients[tap] *
                    expected_state[position];
            }
            expected[offset + frame] = (float)accumulator;
            expected_cursor = (expected_cursor + 1u) % 5u;
        }
        offset += count;
    }

    assert(offset == 37u);
    assert(filter.cursor == expected_cursor);
    for (i = 0u; i < 37u; ++i) {
        assert(actual[i] == expected[i]);
    }
    for (i = 0u; i < 5u; ++i) {
        assert(actual_state[i] == expected_state[i]);
    }
}

int main(void) {
    ventu_dsp_engine engine;
    ventu_dsp_biquad biquad;
    ventu_dsp_fir fir;
    ventu_dsp_limiter limiter;
    ventu_dsp_block_stats stats;
    float input[128];
    float output[128];
    float state[4];
    float reference_samples[4800u * 2u];
    ventu_audio_buffer reference_audio;
    ventu_audio_reference_stats reference_stats;
    const float coefficients[4] = {0.25f, 0.25f, 0.25f, 0.25f};
    size_t i;

    test_fir_ring_wrap_matches_reference();
    assert(ventu_dsp_engine_init(&engine, 48000u, 128u) == 0);
    assert(strcmp(ventu_dsp_backend_name(engine.backend), "portable-c11-scalar") == 0);
    assert(ventu_dsp_engine_init(&engine, 1000u, 128u) != 0);

    {
        ventu_dsp_biquad risky = {2.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
        const float risky_input[2] = {1.0f, FLT_MAX};
        float risky_output[2] = {-71.0f, -72.0f};
        assert(ventu_dsp_biquad_process(
            &risky, risky_input, risky_output, 2u) == -2);
        assert(risky_output[0] == -71.0f && risky_output[1] == -72.0f);
        assert(risky.z1 == 0.0 && risky.z2 == 0.0);
    }

    {
        const float risky_coefficients[2] = {FLT_MAX, FLT_MAX};
        const float risky_input[2] = {1.0f, 1.0f};
        float risky_state[2] = {0.0f, 0.0f};
        float risky_output[2] = {-81.0f, -82.0f};
        ventu_dsp_fir risky;
        assert(ventu_dsp_fir_init(&risky, risky_coefficients, 2u,
            risky_state, 2u) == 0);
        assert(ventu_dsp_fir_process(
            &risky, risky_input, risky_output, 2u) == -2);
        assert(risky.cursor == 0u);
        assert(risky_state[0] == 0.0f && risky_state[1] == 0.0f);
        assert(risky_output[0] == -81.0f && risky_output[1] == -82.0f);
    }

    for (i = 0u; i < 128u; ++i) {
        input[i] = (float)sin(2.0 * 3.141592653589793 * 440.0 * (double)i / 48000.0);
    }
    assert(ventu_dsp_biquad_lowpass_init(&biquad, 48000u, 5000.0, 0.707) == 0);
    assert(ventu_dsp_engine_biquad_process(&engine, &biquad, input, output, 128u) == 0);
    {
        double z1 = biquad.z1, z2 = biquad.z2;
        assert(ventu_dsp_engine_biquad_process(&engine, &biquad, input, output, 129u) != 0);
        assert(biquad.z1 == z1 && biquad.z2 == z2);
    }
    assert(ventu_dsp_measure_block(output, 128u, &stats) == 0 && stats.rms > 0.0);
    ventu_dsp_biquad_reset(&biquad);

    assert(ventu_dsp_fir_init(&fir, coefficients, 4u, state, 4u) == 0);
    assert(ventu_dsp_engine_fir_process(&engine, &fir, input, output, 128u) == 0);
    {
        size_t cursor = fir.cursor;
        float saved_state[4];
        memcpy(saved_state, state, sizeof(state));
        for (i = 0u; i < 128u; ++i) output[i] = -123.0f;
        coefficients[2] = NAN;
        assert(ventu_dsp_fir_process(&fir, input, output, 128u) == -1);
        assert(fir.cursor == cursor);
        assert(memcmp(state, saved_state, sizeof(state)) == 0);
        for (i = 0u; i < 128u; ++i) assert(output[i] == -123.0f);
        coefficients[2] = 0.25f;
        assert(ventu_dsp_engine_fir_process(&engine, &fir, input, output, 129u) != 0);
        assert(fir.cursor == cursor && memcmp(state, saved_state, sizeof(state)) == 0);
    }
    ventu_dsp_fir_reset(&fir);

    assert(ventu_dsp_limiter_init(&limiter, 48000u, -1.0, 0.1, 80.0) == 0);
    for (i = 0u; i < 128u; ++i) {
        input[i] = 1.5f;
    }
    assert(ventu_dsp_engine_limiter_process(&engine, &limiter, input, output, 128u) == 0);
    {
        double envelope = limiter.envelope;
        assert(ventu_dsp_engine_limiter_process(&engine, &limiter, input, output, 129u) != 0);
        assert(limiter.envelope == envelope);
    }
    assert(fabs((double)output[0]) <= limiter.threshold + 1e-6);
    assert(fabs((double)output[127]) <= limiter.threshold + 1e-6);

    /* A one-sample transient immediately after reset must never exceed the
     * configured sample ceiling, even while the smoothed envelope is low. */
    ventu_dsp_limiter_reset(&limiter);
    for (i = 0u; i < 128u; ++i) {
        input[i] = 0.0f;
    }
    input[0] = 2.0f;
    assert(ventu_dsp_engine_limiter_process(&engine, &limiter, input, output, 128u) == 0);
    assert(fabs((double)output[0]) <= limiter.threshold + 1e-6);
    for (i = 1u; i < 128u; ++i) {
        assert(fabs((double)output[i]) <= limiter.threshold + 1e-6);
    }

    for (i = 0u; i < 4800u; ++i) {
        const double time = (double)i / 48000.0;
        const float sample = (float)(0.42 * sin(2.0 * 3.141592653589793 * 110.0 * time)
            + 0.14 * sin(2.0 * 3.141592653589793 * 2100.0 * time));
        reference_samples[i * 2u] = sample;
        reference_samples[i * 2u + 1u] = sample;
    }
    reference_audio.samples = reference_samples;
    reference_audio.frames = 4800u;
    reference_audio.sample_rate = 48000u;
    reference_audio.channels = 2u;
    assert(ventu_audio_analyze_reference(&reference_audio, &reference_stats) == 0);
    assert(reference_stats.rms > 0.0);
    assert(reference_stats.low_band_ratio > reference_stats.high_band_ratio);
    assert(fabs(reference_stats.low_band_ratio + reference_stats.mid_band_ratio
        + reference_stats.high_band_ratio - 1.0) < 1.0e-6);
    reference_samples[0] = NAN;
    assert(ventu_audio_analyze_reference(&reference_audio, &reference_stats) != 0);
    reference_samples[0] = 0.0f;

    input[0] = NAN;
    assert(ventu_dsp_measure_block(input, 128u, &stats) == 0 && stats.non_finite_samples == 1u);
    assert(ventu_dsp_engine_biquad_process(&engine, &biquad, input, output, 128u) != 0);

    /* A late numerical failure must not publish an output prefix or new state. */
    {
        ventu_dsp_biquad invalid_late = {DBL_MAX, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
        const float late_overflow[] = {0.0f, 2.0f};
        float untouched[] = {-17.0f, -19.0f};
        assert(ventu_dsp_biquad_process(
            &invalid_late, late_overflow, untouched, 2u) == -2);
        assert(untouched[0] == -17.0f && untouched[1] == -19.0f);
        assert(invalid_late.z1 == 0.0 && invalid_late.z2 == 0.0);
    }
    {
        const float huge_coefficient[] = {FLT_MAX};
        const float late_overflow[] = {0.0f, 2.0f};
        float unchanged_state[] = {23.0f};
        float untouched[] = {-31.0f, -37.0f};
        ventu_dsp_fir invalid_late = {
            huge_coefficient, unchanged_state, 1u, 0u
        };
        assert(ventu_dsp_fir_process(
            &invalid_late, late_overflow, untouched, 2u) == -2);
        assert(untouched[0] == -31.0f && untouched[1] == -37.0f);
        assert(unchanged_state[0] == 23.0f && invalid_late.cursor == 0u);
    }

    /* Partial overlap is safe because the complete output block is staged. */
    {
        ventu_dsp_limiter reference_limiter, overlap_limiter;
        float reference_input[] = {0.5f, 1.5f, -1.25f, 0.25f};
        float reference_output[4] = {0};
        float overlap_buffer[] = {0.5f, 1.5f, -1.25f, 0.25f, 0.0f};
        assert(ventu_dsp_limiter_init(&reference_limiter, 48000u, -3.0, 0.1, 80.0) == 0);
        assert(ventu_dsp_limiter_init(&overlap_limiter, 48000u, -3.0, 0.1, 80.0) == 0);
        assert(ventu_dsp_limiter_process(
            &reference_limiter, reference_input, reference_output, 4u) == 0);
        assert(ventu_dsp_limiter_process(
            &overlap_limiter, overlap_buffer, overlap_buffer + 1, 4u) == 0);
        for (i = 0u; i < 4u; ++i)
            assert(fabs((double)reference_output[i] -
                        (double)overlap_buffer[i + 1u]) < 1e-7);
        assert(fabs(reference_limiter.envelope - overlap_limiter.envelope) < 1e-12);
    }
    return 0;
}
