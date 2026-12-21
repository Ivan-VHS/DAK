#ifndef DAK_VENTUSAMPLE_ADAPTER_H
#define DAK_VENTUSAMPLE_ADAPTER_H

#include <dak/continuum_state.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_VENTU_STYLE_COUNT 14u
#define DAK_VENTU_MAX_BARS 2u
#define DAK_VENTU_MAX_ACTIVE_PREVIEWS 4u

typedef struct dak_ventu_preview_request_v1 {
    uint32_t struct_size;
    uint32_t style;
    uint32_t sample_rate_hz;
    uint32_t bars;
    uint32_t bpm;
    int32_t seed;
} dak_ventu_preview_request_v1;

typedef struct dak_ventu_spatial_request_v1 {
    uint32_t struct_size;
    uint32_t sample_rate_hz;
    uint64_t frame_count;
    float x_m;
    float y_m;
    float z_m;
    float gain;
} dak_ventu_spatial_request_v1;

typedef struct dak_ventu_preview_info_v1 {
    uint32_t struct_size;
    uint32_t sample_rate_hz;
    uint32_t channels;
    uint32_t reserved;
    uint64_t token;
    uint64_t generation;
    uint64_t frame_count;
    double peak;
    double rms;
} dak_ventu_preview_info_v1;

/*
 * Render a bounded deterministic offline stereo PCM preview through the
 * VentuSample native C++20 engine. PCM stays owned by the adapter registry.
 * Only opaque generation-bound buffer identity and audio metadata enter
 * dak_global_state_v1; raw addresses never cross the GlobalState ABI.
 */
dak_continuum_result dak_ventu_preview_render(
    dak_global_state_store *store,
    const dak_ventu_preview_request_v1 *request,
    uint64_t source_timestamp_ns,
    dak_ventu_preview_info_v1 *out_info);

/*
 * Render a bounded offline mono source into a generation-bound binaural
 * stereo buffer using the VentuSample C11 spatial DSP. The caller owns the
 * source buffer for this call only; the adapter owns rendered PCM afterward.
 */
dak_continuum_result dak_ventu_spatial_render(
    dak_global_state_store *store,
    const float *mono_samples,
    const dak_ventu_spatial_request_v1 *request,
    uint64_t source_timestamp_ns,
    dak_ventu_preview_info_v1 *out_info);

/* Pin an immutable PCM buffer until dak_ventu_preview_unpin is called. */
dak_continuum_result dak_ventu_preview_pin(
    uint64_t token,
    uint64_t generation,
    const float **out_samples,
    uint64_t *out_sample_count);

dak_continuum_result dak_ventu_preview_unpin(
    uint64_t token,
    uint64_t generation);

/*
 * Retire a preview. Existing pinned views stay valid; storage is released
 * after the last pin is returned. A new render receives a new token.
 */
dak_continuum_result dak_ventu_preview_release(
    dak_global_state_store *store,
    uint64_t token,
    uint64_t generation,
    uint64_t source_timestamp_ns);

#ifdef __cplusplus
}
#endif

#endif
