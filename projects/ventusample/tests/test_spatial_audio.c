#include "spatial_audio.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static double channel_energy(const float *stereo, size_t frames, size_t channel)
{
    double total = 0.0;
    size_t i;
    for (i = 0u; i < frames; ++i) {
        const double sample = stereo[i * 2u + channel];
        total += sample * sample;
    }
    return total;
}

int main(void)
{
    enum { FRAMES = 4800 };
    float mono[FRAMES];
    float center[FRAMES * 2];
    float left[FRAMES * 2];
    float right[FRAMES * 2];
    float far[FRAMES * 2];
    ventu_spatial_position_v1 position = {0.0f, 0.0f, -1.0f, 1.0f};
    size_t i;

    for (i = 0u; i < FRAMES; ++i) {
        mono[i] = (float)(0.35 * sin(2.0 * 3.141592653589793 * 440.0 *
                                     (double)i / 48000.0));
    }

    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 48000u,
        &position, center, FRAMES * 2u) == VENTU_SPATIAL_OK);
    for (i = 0u; i < FRAMES * 2u; i += 2u) {
        assert(isfinite(center[i]));
        assert(isfinite(center[i + 1u]));
        assert(fabsf(center[i] - center[i + 1u]) < 1.0e-6f);
    }

    position.x_m = -1.0f;
    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 48000u,
        &position, left, FRAMES * 2u) == VENTU_SPATIAL_OK);
    position.x_m = 1.0f;
    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 48000u,
        &position, right, FRAMES * 2u) == VENTU_SPATIAL_OK);
    assert(channel_energy(left, FRAMES, 0u) > channel_energy(left, FRAMES, 1u));
    assert(channel_energy(right, FRAMES, 1u) > channel_energy(right, FRAMES, 0u));

    position.x_m = 0.0f;
    position.z_m = -4.0f;
    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 48000u,
        &position, far, FRAMES * 2u) == VENTU_SPATIAL_OK);
    assert(channel_energy(far, FRAMES, 0u) < channel_energy(center, FRAMES, 0u));

    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 48000u,
        &position, far, FRAMES) == VENTU_SPATIAL_BUFFER_TOO_SMALL);
    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 7000u,
        &position, far, FRAMES * 2u) == VENTU_SPATIAL_INVALID_FORMAT);
    assert(ventu_spatial_render_mono_v1(mono, VENTU_SPATIAL_MAX_FRAMES + 1u,
        48000u, &position, far, UINT64_MAX) == VENTU_SPATIAL_LIMIT_EXCEEDED);
    position.gain = 1.5f;
    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 48000u,
        &position, far, FRAMES * 2u) == VENTU_SPATIAL_INVALID_ARGUMENT);
    position.gain = 1.0f;
    position.z_m = 0.0f;
    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 48000u,
        &position, far, FRAMES * 2u) == VENTU_SPATIAL_INVALID_ARGUMENT);

    mono[3] = NAN;
    position.z_m = -1.0f;
    assert(ventu_spatial_render_mono_v1(mono, FRAMES, 48000u,
        &position, far, FRAMES * 2u) == VENTU_SPATIAL_NON_FINITE_SAMPLE);

    assert(strcmp(ventu_spatial_status_name(VENTU_SPATIAL_OK), "ok") == 0);
    puts("VENTU_SPATIAL_AUDIO:PASS");
    return 0;
}
