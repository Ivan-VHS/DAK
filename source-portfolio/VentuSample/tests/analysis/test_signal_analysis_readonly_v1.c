#ifdef NDEBUG
#undef NDEBUG
#endif

#include "analysis/signal_analysis_v1.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TEST_FRAMES 480u

int main(void) {
    float rendered_pcm[TEST_FRAMES * 2u];
    float preserved_pcm[TEST_FRAMES * 2u];
    float invalid_pcm[2] = {NAN, 0.0f};
    ventusample_audio_buffer_view_v1 view;
    ventusample_audio_analysis_v1 first = {0};
    ventusample_audio_analysis_v1 second = {0};
    ventusample_audio_analysis_v1 before_invalid;
    size_t frame;

    for (frame = 0u; frame < TEST_FRAMES; ++frame) {
        const float left = (frame % 2u) == 0u ? 0.25f : -0.25f;
        rendered_pcm[frame * 2u] = left;
        rendered_pcm[frame * 2u + 1u] = -left;
    }
    memcpy(preserved_pcm, rendered_pcm, sizeof(rendered_pcm));

    view.samples = rendered_pcm;
    view.frames = TEST_FRAMES;
    view.sample_rate = 48000u;
    view.channels = 2u;

    assert(ventusample_audio_analyze_v1(&view, &first) == VENTUSAMPLE_AUDIO_DSP_OK);
    assert(memcmp(rendered_pcm, preserved_pcm, sizeof(rendered_pcm)) == 0);
    assert(first.frames == TEST_FRAMES);
    assert(first.sample_rate == 48000u);
    assert(first.channels == 2u);
    assert(first.peak == 0.25);
    assert(first.rms == 0.25);
    assert(first.mid_rms == 0.0);
    assert(first.side_rms == 0.25);
    assert(first.stereo_correlation_valid == 1);
    assert(first.stereo_correlation == -1.0);

    assert(ventusample_audio_analyze_v1(&view, &second) == VENTUSAMPLE_AUDIO_DSP_OK);
    assert(first.frames == second.frames);
    assert(first.peak == second.peak);
    assert(first.rms == second.rms);
    assert(first.side_rms == second.side_rms);
    assert(first.stereo_correlation == second.stereo_correlation);
    assert(memcmp(rendered_pcm, preserved_pcm, sizeof(rendered_pcm)) == 0);

    memcpy(&before_invalid, &first, sizeof(first));
    view.samples = invalid_pcm;
    view.frames = 1u;
    assert(ventusample_audio_analyze_v1(&view, &first)
           == VENTUSAMPLE_AUDIO_DSP_INVALID_ARGUMENT);
    assert(memcmp(&first, &before_invalid, sizeof(first)) == 0);

    puts("VENTUSAMPLE_GENREFLOW_READ_ONLY_ANALYSIS:PASS");
    return 0;
}
