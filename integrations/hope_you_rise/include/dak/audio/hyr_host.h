#ifndef DAK_AUDIO_HYR_HOST_H
#define DAK_AUDIO_HYR_HOST_H

#include "hyr/audio.h"

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_HYR_AUDIO_HOST_SCHEMA "dak.hope-you-rise.audio-host/v1"

typedef enum DakHyrAudioFormat {
    DAK_HYR_AUDIO_F32 = 1,
    DAK_HYR_AUDIO_S16 = 2
} DakHyrAudioFormat;

typedef enum DakHyrAudioHostStatus {
    DAK_HYR_AUDIO_HOST_OK = 0,
    DAK_HYR_AUDIO_HOST_INVALID,
    DAK_HYR_AUDIO_HOST_CAPACITY,
    DAK_HYR_AUDIO_HOST_STALE_GENERATION,
    DAK_HYR_AUDIO_HOST_NOT_RUNNING,
    DAK_HYR_AUDIO_HOST_ENGINE_ERROR,
    DAK_HYR_AUDIO_HOST_UNSUPPORTED
} DakHyrAudioHostStatus;

typedef enum DakHyrAudioHostState {
    DAK_HYR_AUDIO_HOST_CLOSED = 0,
    DAK_HYR_AUDIO_HOST_OPEN,
    DAK_HYR_AUDIO_HOST_RUNNING,
    DAK_HYR_AUDIO_HOST_PAUSED,
    DAK_HYR_AUDIO_HOST_FAULTED
} DakHyrAudioHostState;

typedef struct DakHyrAudioHostConfig {
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t period_frames;
    uint32_t stream_generation;
    DakHyrAudioFormat format;
} DakHyrAudioHostConfig;

typedef struct DakHyrAudioHostStats {
    uint64_t callbacks;
    uint64_t rendered_frames;
    uint64_t silent_frames;
    uint64_t stale_callbacks;
    uint64_t failed_callbacks;
} DakHyrAudioHostStats;

typedef struct DakHyrAudioHost {
    HyrAudioEngine *engine;
    DakHyrAudioHostConfig config;
    float *conversion_scratch;
    size_t conversion_scratch_samples;
    atomic_uint state;
    atomic_uint_fast64_t callbacks;
    atomic_uint_fast64_t rendered_frames;
    atomic_uint_fast64_t silent_frames;
    atomic_uint_fast64_t stale_callbacks;
    atomic_uint_fast64_t failed_callbacks;
} DakHyrAudioHost;

DakHyrAudioHostStatus dak_hyr_audio_host_init(
    DakHyrAudioHost *host,
    HyrAudioEngine *engine,
    DakHyrAudioHostConfig config,
    float *conversion_scratch,
    size_t conversion_scratch_samples);

DakHyrAudioHostStatus dak_hyr_audio_host_start(DakHyrAudioHost *host);
DakHyrAudioHostStatus dak_hyr_audio_host_pause(DakHyrAudioHost *host);
DakHyrAudioHostStatus dak_hyr_audio_host_fault(DakHyrAudioHost *host);
DakHyrAudioHostStatus dak_hyr_audio_host_close(DakHyrAudioHost *host);

DakHyrAudioHostStatus dak_hyr_audio_host_render(
    DakHyrAudioHost *host,
    uint32_t stream_generation,
    void *output,
    size_t output_bytes,
    uint32_t frames);

DakHyrAudioHostStatus dak_hyr_audio_host_stats_snapshot(
    const DakHyrAudioHost *host,
    DakHyrAudioHostStats *out_stats);

#ifdef __cplusplus
}
#endif

#endif
