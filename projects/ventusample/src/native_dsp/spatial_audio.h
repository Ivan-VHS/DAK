#ifndef VENTU_SPATIAL_AUDIO_H
#define VENTU_SPATIAL_AUDIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VENTU_SPATIAL_AUDIO_ABI_VERSION 1u
#define VENTU_SPATIAL_MAX_SAMPLE_RATE 192000u
#define VENTU_SPATIAL_MAX_SECONDS 30u
#define VENTU_SPATIAL_MAX_FRAMES (VENTU_SPATIAL_MAX_SAMPLE_RATE * VENTU_SPATIAL_MAX_SECONDS)

typedef enum ventu_spatial_status {
    VENTU_SPATIAL_OK = 0,
    VENTU_SPATIAL_INVALID_ARGUMENT = 1,
    VENTU_SPATIAL_INVALID_FORMAT = 2,
    VENTU_SPATIAL_LIMIT_EXCEEDED = 3,
    VENTU_SPATIAL_NON_FINITE_SAMPLE = 4,
    VENTU_SPATIAL_BUFFER_TOO_SMALL = 5
} ventu_spatial_status;

/*
 * Listener is at the origin; +X points right, +Y points up, and -Z is
 * forward. Coordinates are metres. Gain is linear and bounded to [0, 1].
 */
typedef struct ventu_spatial_position_v1 {
    float x_m;
    float y_m;
    float z_m;
    float gain;
} ventu_spatial_position_v1;

/*
 * Offline mono-to-binaural renderer.
 *
 * Uses distance attenuation, interaural time difference, interaural level
 * difference, and a small elevation/azimuth-dependent FIR head-shadow model.
 * It is intentionally self-contained: no device, network, allocation,
 * locks, file access, or global mutable state. Output is interleaved L/R
 * float PCM. Input and output buffers must not overlap.
 */
ventu_spatial_status ventu_spatial_render_mono_v1(
    const float *mono_input,
    uint64_t frame_count,
    uint32_t sample_rate_hz,
    const ventu_spatial_position_v1 *position,
    float *stereo_output,
    uint64_t stereo_output_capacity_floats
);

const char *ventu_spatial_status_name(ventu_spatial_status status);

#ifdef __cplusplus
}
#endif
#endif
