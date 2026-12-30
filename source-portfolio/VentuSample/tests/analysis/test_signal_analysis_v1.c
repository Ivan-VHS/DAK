#include "analysis/signal_analysis_v1.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void require(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAILED: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

static void test_mono_analysis(void) {
    const float samples[] = {0.25f, -0.25f, 0.25f, -0.25f};
    const ventusample_audio_buffer_view_v1 audio = {samples, 4u, 48000u, 1u};
    ventusample_audio_analysis_v1 analysis = {0};
    require(ventusample_audio_analyze_v1(&audio, &analysis) == VENTUSAMPLE_AUDIO_DSP_OK,
            "mono input should be analyzed");
    require(analysis.frames == 4u && analysis.channels == 1u,
            "frame and channel metadata should be retained");
    require(fabs(analysis.left_rms - 0.25) < 1.0e-6,
            "mono RMS should match the input amplitude");
    require(analysis.right_rms == 0.0 && analysis.side_rms == 0.0,
            "mono input should not invent a right or side channel");
    require(!analysis.stereo_correlation_valid,
            "stereo correlation must be unavailable for mono input");
}

static void test_antiphase_stereo(void) {
    float samples[2048u * 2u];
    ventusample_audio_buffer_view_v1 audio = {samples, 2048u, 48000u, 2u};
    ventusample_audio_analysis_v1 analysis = {0};
    size_t frame;
    for (frame = 0u; frame < 2048u; ++frame) {
        const float left = (float)sin(2.0 * 3.14159265358979323846 * 440.0
                                      * (double)frame / 48000.0);
        samples[frame * 2u] = left;
        samples[frame * 2u + 1u] = -left;
    }
    require(ventusample_audio_analyze_v1(&audio, &analysis) == VENTUSAMPLE_AUDIO_DSP_OK,
            "stereo input should be analyzed");
    require(analysis.stereo_correlation_valid,
            "non-silent stereo input should expose correlation");
    require(analysis.stereo_correlation < -0.999,
            "anti-phase stereo should be measured as negative correlation");
    require(analysis.mid_rms < 1.0e-6 && analysis.side_rms > 0.5,
            "mid-side energy should expose the anti-phase image");
}

static void test_dc_and_full_scale_counts(void) {
    const float samples[] = {1.25f, 1.25f, 0.25f, 0.25f};
    const ventusample_audio_buffer_view_v1 audio = {samples, 4u, 48000u, 1u};
    ventusample_audio_analysis_v1 analysis = {0};
    require(ventusample_audio_analyze_v1(&audio, &analysis) == VENTUSAMPLE_AUDIO_DSP_OK,
            "finite over-range samples should remain analyzable");
    require(fabs(analysis.left_dc_offset - 0.75) < 1.0e-6,
            "DC offset should be reported, not silently removed");
    require(analysis.over_full_scale_samples == 2u,
            "full-scale exceedances should be counted per sample");
    require(fabs(analysis.peak - 1.25) < 1.0e-6,
            "peak should preserve the original over-range magnitude");
}

static void test_band_analysis(void) {
    float samples[4096u];
    ventusample_audio_buffer_view_v1 audio = {samples, 4096u, 48000u, 1u};
    ventusample_audio_analysis_v1 low = {0};
    ventusample_audio_analysis_v1 high = {0};
    size_t frame;
    for (frame = 0u; frame < 4096u; ++frame)
        samples[frame] = (float)(0.5 * sin(2.0 * 3.14159265358979323846 * 60.0
                                         * (double)frame / 48000.0));
    require(ventusample_audio_analyze_v1(&audio, &low) == VENTUSAMPLE_AUDIO_DSP_OK,
            "low frequency fixture should analyze");
    for (frame = 0u; frame < 4096u; ++frame)
        samples[frame] = (float)(0.5 * sin(2.0 * 3.14159265358979323846 * 9000.0
                                         * (double)frame / 48000.0));
    require(ventusample_audio_analyze_v1(&audio, &high) == VENTUSAMPLE_AUDIO_DSP_OK,
            "high frequency fixture should analyze");
    require(low.low_band_rms > low.high_band_rms * 8.0,
            "low-band analysis should identify a low-frequency fixture");
    require(high.high_band_rms > high.low_band_rms * 3.0,
            "high-band analysis should identify a high-frequency fixture");
}

static void test_invalid_input_does_not_publish_partial_output(void) {
    const float samples[] = {0.0f, NAN};
    const ventusample_audio_buffer_view_v1 audio = {samples, 2u, 48000u, 1u};
    ventusample_audio_analysis_v1 analysis = {0};
    analysis.frames = 77u;
    require(ventusample_audio_analyze_v1(&audio, &analysis)
                == VENTUSAMPLE_AUDIO_DSP_INVALID_ARGUMENT,
            "non-finite samples should be rejected");
    require(analysis.frames == 77u,
            "failed analysis must leave the caller output unchanged");
}

static void test_invalid_shapes(void) {
    const float samples[] = {0.0f, 0.0f, 0.0f};
    ventusample_audio_analysis_v1 analysis = {0};
    ventusample_audio_buffer_view_v1 audio = {samples, 1u, 48000u, 3u};
    require(ventusample_audio_analyze_v1(&audio, &analysis)
                == VENTUSAMPLE_AUDIO_DSP_INVALID_ARGUMENT,
            "more than two channels should be rejected");
    audio.channels = 1u;
    audio.sample_rate = 7999u;
    require(ventusample_audio_analyze_v1(&audio, &analysis)
                == VENTUSAMPLE_AUDIO_DSP_INVALID_ARGUMENT,
            "sample rates below the contract should be rejected");
    audio.sample_rate = 48000u;
    audio.frames = 0u;
    require(ventusample_audio_analyze_v1(&audio, &analysis)
                == VENTUSAMPLE_AUDIO_DSP_INVALID_ARGUMENT,
            "empty buffers should be rejected");
}

int main(void) {
    test_mono_analysis();
    test_antiphase_stereo();
    test_dc_and_full_scale_counts();
    test_band_analysis();
    test_invalid_input_does_not_publish_partial_output();
    test_invalid_shapes();
    puts("VentuSample offline audio DSP analysis tests passed.");
    return EXIT_SUCCESS;
}
