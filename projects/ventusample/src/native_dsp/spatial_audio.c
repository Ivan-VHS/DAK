#include "spatial_audio.h"

#include <math.h>
#include <stddef.h>

#define VENTU_SPATIAL_SPEED_OF_SOUND 343.0f
#define VENTU_SPATIAL_HEAD_RADIUS_M 0.0875f
#define VENTU_SPATIAL_MAX_DELAY_SAMPLES 64u
#define VENTU_SPATIAL_RING_SIZE 128u

static float clampf(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static float finite_or_zero(float value)
{
    return isfinite(value) ? value : 0.0f;
}

static float interpolate(float near_value, float far_value, float amount)
{
    return near_value + (far_value - near_value) * amount;
}

static float render_ear(
    const float history[VENTU_SPATIAL_RING_SIZE],
    uint64_t frame,
    uint32_t delay_samples,
    float far_shadow,
    float elevation_abs)
{
    const float near_taps[4] = {0.76f, 0.16f, 0.055f, 0.025f};
    const float far_taps[4] = {0.50f, 0.27f, 0.15f, 0.08f};
    const float elevation_tilt = 0.035f * elevation_abs;
    const float taps[4] = {
        interpolate(near_taps[0], far_taps[0], far_shadow) - elevation_tilt,
        interpolate(near_taps[1], far_taps[1], far_shadow) + elevation_tilt,
        interpolate(near_taps[2], far_taps[2], far_shadow),
        interpolate(near_taps[3], far_taps[3], far_shadow)
    };
    float output = 0.0f;
    unsigned tap;

    for (tap = 0u; tap < 4u; ++tap) {
        const uint64_t age = (uint64_t)delay_samples + (uint64_t)tap;
        if (age <= frame) {
            const uint64_t source_frame = frame - age;
            output += history[source_frame % VENTU_SPATIAL_RING_SIZE] * taps[tap];
        }
    }
    return output * (1.0f - 0.35f * far_shadow);
}

ventu_spatial_status ventu_spatial_render_mono_v1(
    const float *input,
    uint64_t frame_count,
    uint32_t sample_rate,
    const ventu_spatial_position_v1 *position,
    float *output,
    uint64_t output_capacity)
{
    float history[VENTU_SPATIAL_RING_SIZE] = {0.0f};
    float azimuth;
    float elevation;
    float distance;
    float lateral;
    float distance_gain;
    float maximum_delay;
    uint32_t delay_far = 0u;
    uint64_t required;
    uint64_t frame;

    if (input == NULL || position == NULL || output == NULL || frame_count == 0u)
        return VENTU_SPATIAL_INVALID_ARGUMENT;
    if (sample_rate < 8000u || sample_rate > VENTU_SPATIAL_MAX_SAMPLE_RATE)
        return VENTU_SPATIAL_INVALID_FORMAT;
    if (frame_count > (uint64_t)sample_rate * VENTU_SPATIAL_MAX_SECONDS ||
        frame_count > UINT64_MAX / UINT64_C(2))
        return VENTU_SPATIAL_LIMIT_EXCEEDED;
    required = frame_count * UINT64_C(2);
    if (output_capacity < required) return VENTU_SPATIAL_BUFFER_TOO_SMALL;

    if (!isfinite(position->x_m) || !isfinite(position->y_m) ||
        !isfinite(position->z_m) || !isfinite(position->gain) ||
        position->x_m < -100.0f || position->x_m > 100.0f ||
        position->y_m < -100.0f || position->y_m > 100.0f ||
        position->z_m < -100.0f || position->z_m > 100.0f ||
        position->gain < 0.0f || position->gain > 1.0f)
        return VENTU_SPATIAL_INVALID_ARGUMENT;

    distance = sqrtf(position->x_m * position->x_m +
                     position->y_m * position->y_m +
                     position->z_m * position->z_m);
    if (!isfinite(distance) || distance < 0.05f) return VENTU_SPATIAL_INVALID_ARGUMENT;

    azimuth = atan2f(position->x_m, -position->z_m);
    elevation = atan2f(position->y_m,
        sqrtf(position->x_m * position->x_m + position->z_m * position->z_m));
    lateral = clampf(sinf(azimuth), -1.0f, 1.0f);
    distance_gain = position->gain / fmaxf(1.0f, distance);
    maximum_delay = (VENTU_SPATIAL_HEAD_RADIUS_M / VENTU_SPATIAL_SPEED_OF_SOUND) *
                    (float)sample_rate * 2.0f;
    if (maximum_delay > (float)VENTU_SPATIAL_MAX_DELAY_SAMPLES)
        maximum_delay = (float)VENTU_SPATIAL_MAX_DELAY_SAMPLES;
    delay_far = (uint32_t)lroundf(fabsf(lateral) * maximum_delay);

    for (frame = 0u; frame < frame_count; ++frame) {
        if (!isfinite(input[frame])) return VENTU_SPATIAL_NON_FINITE_SAMPLE;
    }

    for (frame = 0u; frame < frame_count; ++frame) {
        const float sample = input[frame];
        const uint64_t slot = frame % VENTU_SPATIAL_RING_SIZE;
        const uint32_t left_delay = lateral > 0.0f ? delay_far : 0u;
        const uint32_t right_delay = lateral < 0.0f ? delay_far : 0u;
        const float left_shadow = lateral > 0.0f ? fabsf(lateral) : 0.0f;
        const float right_shadow = lateral < 0.0f ? fabsf(lateral) : 0.0f;
        float left;
        float right;

        history[slot] = sample;
        left = render_ear(history, frame, left_delay, left_shadow, fabsf(elevation));
        right = render_ear(history, frame, right_delay, right_shadow, fabsf(elevation));

        /* Keep the renderer headroom-safe; no limiter or normalization pass. */
        output[frame * UINT64_C(2)] = finite_or_zero(left * distance_gain);
        output[frame * UINT64_C(2) + UINT64_C(1)] = finite_or_zero(right * distance_gain);
    }
    return VENTU_SPATIAL_OK;
}

const char *ventu_spatial_status_name(ventu_spatial_status status)
{
    switch (status) {
    case VENTU_SPATIAL_OK: return "ok";
    case VENTU_SPATIAL_INVALID_ARGUMENT: return "invalid-argument";
    case VENTU_SPATIAL_INVALID_FORMAT: return "invalid-format";
    case VENTU_SPATIAL_LIMIT_EXCEEDED: return "limit-exceeded";
    case VENTU_SPATIAL_NON_FINITE_SAMPLE: return "non-finite-sample";
    case VENTU_SPATIAL_BUFFER_TOO_SMALL: return "buffer-too-small";
    }
    return "unknown";
}
