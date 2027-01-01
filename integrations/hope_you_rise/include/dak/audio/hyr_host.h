#ifndef DAK_AUDIO_HYR_HOST_H
#define DAK_AUDIO_HYR_HOST_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#include <atomic>
typedef std::atomic<uint_least32_t> DakHyrAtomicUint32;
typedef std::atomic<uint_fast64_t> DakHyrAtomicUint64;
extern "C" {
#else
#include <stdatomic.h>
typedef atomic_uint_least32_t DakHyrAtomicUint32;
typedef atomic_uint_fast64_t DakHyrAtomicUint64;
#endif

#define DAK_HYR_AUDIO_HOST_SCHEMA "dak.hope-you-rise.pcm-output/v2"
#define DAK_HYR_AUDIO_MIN_SAMPLE_RATE 8000u
#define DAK_HYR_AUDIO_MAX_SAMPLE_RATE 192000u
#define DAK_HYR_AUDIO_MAX_PERIOD_FRAMES 2048u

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
    DAK_HYR_AUDIO_HOST_SOURCE_UNAVAILABLE,
    DAK_HYR_AUDIO_HOST_SOURCE_FINISHED,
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
    DakHyrAudioFormat output_format;
} DakHyrAudioHostConfig;

/* Immutable PCM prepared by VentuSample or another admitted asset producer.
 * Sample rate and channel count must match the negotiated output stream:
 * this bridge performs format conversion only, never mixing or DSP. */
typedef struct DakHyrPcmSource {
    const void *samples;
    size_t buffer_bytes;
    uint64_t frame_count;
    uint32_t sample_rate;
    uint32_t channels;
    DakHyrAudioFormat format;
    uint32_t looping;
} DakHyrPcmSource;

typedef struct DakHyrAudioHostStats {
    uint64_t callbacks;
    uint64_t rendered_frames;
    uint64_t silent_frames;
    uint64_t stale_callbacks;
    uint64_t failed_callbacks;
} DakHyrAudioHostStats;

typedef struct DakHyrAudioHost {
    DakHyrAudioHostConfig config;
    const void *source_samples;
    size_t source_bytes;
    uint64_t source_frames;
    uint64_t source_cursor;
    DakHyrAudioFormat source_format;
    uint32_t source_looping;
    DakHyrAtomicUint32 state;
    DakHyrAtomicUint64 callbacks;
    DakHyrAtomicUint64 rendered_frames;
    DakHyrAtomicUint64 silent_frames;
    DakHyrAtomicUint64 stale_callbacks;
    DakHyrAtomicUint64 failed_callbacks;
} DakHyrAudioHost;

/* The platform provider must quiesce its callback before changing the source
 * or releasing source memory. The source remains borrowed and immutable until
 * the stream is paused/closed and the callback has stopped. */
DakHyrAudioHostStatus dak_hyr_audio_host_init(
    DakHyrAudioHost *host,
    DakHyrAudioHostConfig config);
DakHyrAudioHostStatus dak_hyr_audio_host_set_source(
    DakHyrAudioHost *host,
    DakHyrPcmSource source);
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
