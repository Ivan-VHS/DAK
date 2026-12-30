/*
 * Purpose: analyze an in-memory interleaved stereo float buffer.
 * Build/run: cmake --build build --target ventusample-audio-analysis-v1
 * Expected marker: VENTUSAMPLE_EXAMPLE_AUDIO_ANALYSIS:PASS
 */
#include "analysis/signal_analysis_v1.h"

#include <math.h>
#include <stdio.h>

int main(void) {
    const float samples[8] = {
        -0.50f, -0.25f,
         0.50f,  0.25f,
        -0.25f, -0.125f,
         0.25f,  0.125f
    };
    const ventusample_audio_buffer_view_v1 audio = {
        samples,
        4u,
        48000u,
        2u
    };
    ventusample_audio_analysis_v1 analysis = {0};

    if (ventusample_audio_analyze_v1(&audio, &analysis) != VENTUSAMPLE_AUDIO_DSP_OK) {
        fputs("audio analysis rejected a valid stereo buffer\n", stderr);
        return 1;
    }

    if (analysis.frames != 4u || analysis.channels != 2u ||
        analysis.sample_rate != 48000u || fabs(analysis.peak - 0.5) > 1e-6 ||
        analysis.rms <= 0.0 || analysis.stereo_correlation_valid != 1 ||
        fabs(analysis.stereo_correlation - 1.0) > 1e-6) {
        fputs("audio analysis did not match the expected buffer properties\n", stderr);
        return 1;
    }

    printf("frames=%llu peak=%.3f rms=%.3f correlation=%.3f\n",
           (unsigned long long)analysis.frames, analysis.peak, analysis.rms,
           analysis.stereo_correlation);
    puts("VENTUSAMPLE_EXAMPLE_AUDIO_ANALYSIS:PASS");
    return 0;
}
