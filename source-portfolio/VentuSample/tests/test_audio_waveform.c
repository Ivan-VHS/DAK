#include "ventu_audio.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_stereo_envelope_preserves_extrema(void) {
    float samples[] = {
        0.25f, -0.50f,
        0.75f, 0.10f,
        -0.25f, 0.90f,
        -1.00f, 0.30f
    };
    const ventu_audio_buffer audio = { samples, 4u, 48000u, 2u };
    float minimum[2] = { 9.0f, 9.0f };
    float maximum[2] = { 9.0f, 9.0f };

    assert(ventu_audio_build_waveform(&audio, 2u, minimum, maximum) == 0);
    assert(fabsf(minimum[0] - (-0.50f)) < 0.0001f);
    assert(fabsf(maximum[0] - 0.75f) < 0.0001f);
    assert(fabsf(minimum[1] - (-1.00f)) < 0.0001f);
    assert(fabsf(maximum[1] - 0.90f) < 0.0001f);
    assert(samples[0] == 0.25f && samples[7] == 0.30f);
}

static void test_single_column_and_single_channel(void) {
    float samples[] = { -0.8f, 0.2f, 0.4f, 0.9f };
    const ventu_audio_buffer audio = { samples, 4u, 44100u, 1u };
    float minimum = 0.0f;
    float maximum = 0.0f;

    assert(ventu_audio_build_waveform(&audio, 1u, &minimum, &maximum) == 0);
    assert(fabsf(minimum - (-0.8f)) < 0.0001f);
    assert(fabsf(maximum - 0.9f) < 0.0001f);
}

static void test_invalid_requests_leave_outputs_untouched(void) {
    float samples[] = { -0.5f, 0.5f };
    const ventu_audio_buffer audio = { samples, 2u, 48000u, 1u };
    float minimum[2] = { 7.0f, 8.0f };
    float maximum[2] = { 9.0f, 10.0f };

    assert(ventu_audio_build_waveform(&audio, 0u, minimum, maximum) != 0);
    assert(ventu_audio_build_waveform(&audio, 3u, minimum, maximum) != 0);
    assert(ventu_audio_build_waveform(&audio, 1u, minimum, minimum) != 0);
    assert(minimum[0] == 7.0f && minimum[1] == 8.0f);
    assert(maximum[0] == 9.0f && maximum[1] == 10.0f);
}

static void test_non_finite_samples_and_aliasing_are_rejected(void) {
    float invalid_samples[] = { -0.5f, NAN, 0.5f, 0.25f };
    const ventu_audio_buffer invalid_audio = {
        invalid_samples, 4u, 48000u, 1u
    };
    float minimum[2] = { 1.0f, 1.0f };
    float maximum[2] = { 2.0f, 2.0f };
    float finite_samples[] = { -0.5f, 0.25f, 0.5f, 0.75f };
    const ventu_audio_buffer valid_audio = {
        finite_samples, 4u, 48000u, 1u
    };

    assert(ventu_audio_build_waveform(&invalid_audio, 2u, minimum, maximum) != 0);
    assert(minimum[0] == 1.0f && maximum[0] == 2.0f);
    assert(ventu_audio_build_waveform(&valid_audio, 2u,
                                      finite_samples, maximum) != 0);
}

int main(void) {
    test_stereo_envelope_preserves_extrema();
    test_single_column_and_single_channel();
    test_invalid_requests_leave_outputs_untouched();
    test_non_finite_samples_and_aliasing_are_rejected();
    puts("VentuSample waveform envelope tests passed.");
    return 0;
}
